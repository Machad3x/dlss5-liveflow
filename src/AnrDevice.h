#pragma once
#include <vulkan/vulkan.h> // before Qt: its Vulkan headers turn the prototypes off
#include "AnrApi.h"
#include "VkCompute.h"
#include <QImage>
#include <QRecursiveMutex>
#include <QString>
#include <functional>
#include <memory>

// Apex Neural Rendering's library (AnrSdk.h) on a Vulkan device of its own: it needs extensions and features the
// app's device does not enable. AnrSr and AnrFg share one.
class AnrDevice {
public:
    struct Image { VkImage image = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; VkFormat format = VK_FORMAT_UNDEFINED; QSize size; };
    struct Buffer { VkBuffer buffer = VK_NULL_HANDLE; VkDeviceMemory mem = VK_NULL_HANDLE; void *ptr = nullptr; VkDeviceSize size = 0; };
    // A buffer both this device and the app's see: `app` on that one, `own` here.
    struct Shared { VkHostBuffer app; Buffer own; };

    // dir: the SDK's bin folder. app: the device whose card is used and whose frames come and go; null: images only.
    static std::shared_ptr<AnrDevice> open(const QString &dir, VkCompute *app, QString *why);
    ~AnrDevice();
    // The library is not made for two threads, not even with a context each (closing one while the other opens crashes):
    // whatever enters it holds this.
    static QRecursiveMutex &mutex();

    const anr::Interface &api() const { return m_api; }
    anr::Context context() const { return m_ctx; }
    VkCompute *app() const { return m_app; }
    anr::Caps caps(anr::Feature f) const;
    QString lastError() const;

    bool createImage(Image &i, QSize size, VkFormat format); // left in GENERAL, as every image here
    void destroy(Image &i);
    bool createHostBuffer(Buffer &b, VkDeviceSize size);
    void destroy(Buffer &b);
    bool createShared(Shared &s, VkDeviceSize size); // false where the driver cannot
    void destroy(Shared &s);
    // Frames may cross to and from the app's device on the card. Tried once with a real picture: a driver that shares
    // memory wrongly must not reach the screen.
    bool sharing();

    static anr::Resource resource(const Image &i);
    bool run(const std::function<void(VkCommandBuffer)> &record); // submits and waits
    void clear(VkCommandBuffer cb, const Image &i, float value);
    void barrier(VkCommandBuffer cb); // everything written so far is visible to what follows
    void fromApp(VkCommandBuffer cb, const Shared &s); // takes the buffer over from the app's device, and gives it back
    void toApp(VkCommandBuffer cb, const Shared &s);
    void copy(VkCommandBuffer cb, VkBuffer from, const Image &to, VkDeviceSize offset = 0);
    void copy(VkCommandBuffer cb, const Image &from, VkBuffer to);
private:
    AnrDevice() = default;
    bool init(const QString &dir, QString *why);
    uint32_t memoryType(uint32_t bits, VkMemoryPropertyFlags want) const;
    void handOver(VkCommandBuffer cb, VkBuffer b, uint32_t from, uint32_t to);
    QByteArray m_dir;
    void *m_lib = nullptr;
    anr::Interface m_api;
    anr::Context m_ctx = nullptr;
    VkCompute *m_app = nullptr;
    int m_sharing = -1; // not tried yet
    VkInstance m_inst = VK_NULL_HANDLE;
    VkPhysicalDevice m_pd = VK_NULL_HANDLE;
    VkDevice m_dev = VK_NULL_HANDLE;
    VkQueue m_queue = VK_NULL_HANDLE;
    uint32_t m_family = 0;
    VkCommandPool m_pool = VK_NULL_HANDLE;
    VkCommandBuffer m_cmd = VK_NULL_HANDLE;
};
