#pragma once
#include <QImage>
#include <QMutex>
#include <QSize>
#include <QString>
#include <QVulkanDeviceFunctions>
#include <QVulkanFunctions>
#include <QVulkanInstance>
#include <functional>
#include <memory>

struct VkTexture { VkImage image = VK_NULL_HANDLE; VkImageView view = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkFormat format = VK_FORMAT_UNDEFINED; QSize size; };
struct VkHostBuffer { VkBuffer buffer = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; void *ptr = nullptr; VkDeviceSize size = 0; };

struct SharedMemory;
// An RGBA8 frame that stays on the card, from VkCompute::frame(). It is used again once the last holder lets go, on any thread.
using GpuFrame = std::shared_ptr<VkTexture>;

// The app's own Vulkan instance and device (the NVIDIA card), shared by the overlay and the
// frame-generation compute work. Images it creates live in VK_IMAGE_LAYOUT_GENERAL.
class VkCompute {
public:
    ~VkCompute();
    bool init(QString *err);
    QVulkanInstance *instance() { return &m_inst; }
    VkPhysicalDevice physicalDevice() const { return m_pd; }
    VkDevice device() const { return m_dev; }
    VkQueue queue() const { return m_queue; }           // GUI-thread GPU work; guarded by queueMutex()
    QMutex &queueMutex() { return m_queueMutex; }
    VkQueue presentQueue() const { return m_presentQueue; } // the overlay thread only, never locked
    uint32_t family() const { return m_family; }
    QVulkanDeviceFunctions *df() const { return m_df; }
    QVulkanFunctions *f() const { return m_inst.functions(); }

    bool createTexture(VkTexture &t, QSize size, VkFormat format, VkImageUsageFlags extraUsage = 0);
    void destroyTexture(VkTexture &t);
    bool createHostBuffer(VkHostBuffer &b, VkDeviceSize size, bool cached = false);
    bool createDeviceBuffer(VkHostBuffer &b, VkDeviceSize size); // ptr stays null
    void destroyHostBuffer(VkHostBuffer &b);
    // Device memory another Vulkan device of this card can use too (SharedMemory.h); false where the driver cannot.
    bool createSharedBuffer(VkHostBuffer &b, VkDeviceSize size, SharedMemory &out);
    // Between a texture and a shared buffer, handing the buffer over from and to the other device.
    void recordToShared(VkCommandBuffer cb, const VkTexture &t, const VkHostBuffer &b);
    void recordFromShared(VkCommandBuffer cb, const VkHostBuffer &b, const VkTexture &t);
    // BGRA images of other programs of this card (the compositor's), as dma-bufs: the layouts it can read, none where it cannot...
    QList<quint64> dmaBufModifiers() const;
    bool importDmaBuf(VkTexture &t, QSize size, int fd, quint32 offset, quint32 stride, quint64 modifier); // ...one of them (fd stays the caller's)...
    void recordFromDmaBuf(VkCommandBuffer cb, const VkTexture &from, const VkTexture &to); // ...and its copy into an RGBA texture of its size
    GpuFrame frame(QSize size); // null when out of memory; what it holds is left over from earlier use
    // Records into a one-shot command buffer, submits and waits.
    bool runOnce(const std::function<void(VkCommandBuffer)> &record);
    // Copies an RGBA8888 image into `t` (recreated when the size changes).
    bool upload(const QImage &rgba, VkTexture &t);
    // The same in two halves, to share one submit with other work: stageUpload() fills the staging buffer
    // (and makes `t`), recordUpload() records the copy into cb.
    bool stageUpload(const QImage &rgba, VkTexture &t);
    void recordUpload(VkCommandBuffer cb, const VkTexture &t);
    // Records the copy of a GENERAL-layout texture into a readback buffer (the shared one, or dst);
    // readback()/readbackImage() return it after the submit.
    bool recordDownload(VkCommandBuffer cb, const VkTexture &t, VkHostBuffer *dst = nullptr);
    QByteArray readback(const VkTexture &t, const VkHostBuffer *src = nullptr) const;
    QImage readbackImage(const VkTexture &t, const VkHostBuffer *src = nullptr) const; // RGBA8 only
    void barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to);
    void computeBarrier(VkCommandBuffer cb); // all prior shader/transfer writes visible to later work

    // Reads a GENERAL-layout texture back (waits for the GPU). download(): RGBA8 only.
    QImage download(const VkTexture &t);
    QByteArray downloadRaw(const VkTexture &t);

    // Compute pipeline from :/spv/<name>.spv with a push-descriptor set layout.
    struct Pipeline { VkPipeline pipeline = VK_NULL_HANDLE; VkPipelineLayout layout = VK_NULL_HANDLE; VkDescriptorSetLayout set = VK_NULL_HANDLE; };
    bool createPipeline(Pipeline &p, const QString &name, const QList<VkDescriptorSetLayoutBinding> &bindings, uint32_t pushBytes = 0);
    void destroyPipeline(Pipeline &p);
    PFN_vkCmdPushDescriptorSetKHR pushDescriptors = nullptr;

    // out = in + (net - in) * gain on RGBA8 storage images (gain = clamp(intensity, 1, 3)).
    void applyGain(VkCommandBuffer cb, const VkTexture &in, const VkTexture &net, const VkTexture &out, float gain);
    // out = base + (after - before) * amount, the change stretched from after's size to base's.
    void compose(VkCommandBuffer cb, const VkTexture &base, const VkTexture &after, const VkTexture &before, const VkTexture &out, float amount);
    // hud (straight alpha) over frame, its corner at `at`.
    void drawHud(VkCommandBuffer cb, const VkTexture &frame, const VkTexture &hud, QPoint at);
    void copy(VkCommandBuffer cb, const VkTexture &from, const VkTexture &to); // of the same size
    // steady = area average of in at its size; jit (when given) = in bilinearly sampled at pixel centres + jitter.
    void downscale(VkCommandBuffer cb, const VkTexture &in, const VkTexture &steady, const VkTexture *jit, QPointF jitter);
    uint32_t memoryType(uint32_t bits, VkMemoryPropertyFlags want) const;

private:
    QVulkanInstance m_inst;
    VkPhysicalDevice m_pd = VK_NULL_HANDLE;
    VkDevice m_dev = VK_NULL_HANDLE;
    VkQueue m_queue = VK_NULL_HANDLE, m_presentQueue = VK_NULL_HANDLE;
    QMutex m_queueMutex;
    uint32_t m_family = 0;
    VkCommandPool m_pool = VK_NULL_HANDLE;
    QVulkanDeviceFunctions *m_df = nullptr;
    bool createBuffer(VkHostBuffer &b, VkDeviceSize size, int kind);
    VkHostBuffer m_staging, m_readback;
    Pipeline m_gain, m_compose, m_downscale, m_hud;
    PFN_vkGetMemoryFdKHR m_getMemoryFd = nullptr;
    PFN_vkGetMemoryFdPropertiesKHR m_getFdProperties = nullptr; // null: no dma-bufs
    struct FramePool { QMutex mx; bool closed = false; QList<VkTexture> all, idle; };
    std::shared_ptr<FramePool> m_frames = std::make_shared<FramePool>();
};
