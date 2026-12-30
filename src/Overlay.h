#pragma once
#include "Interfaces.h"
#include "VkCompute.h"
#include <QPointer>
#include <QRect>
#include <QScreen>
#include <QWindow>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

// Click-through wlr-layer-shell surface on the overlay layer, drawn with Vulkan.
// Full screen when the target is empty; otherwise sized and placed over `logicalRect` with margins.
// Frames are presented on a dedicated thread: on Wayland vkQueuePresentKHR can block until the
// compositor gets our configure ack, which is dispatched on the GUI thread (deadlock otherwise).
class Overlay : public QWindow, public IOverlay {
    Q_OBJECT
public:
    explicit Overlay(VkCompute *vk);
    ~Overlay() override;
    void setTarget(QRect logicalRect) override;
    void setFullScreen(QScreen *screen); // the whole of that monitor (the primary when null)
    void presentImage(const QImage &rgba) override; // newest image wins; returns immediately
    void presentFrames(const QList<QImage> &frames, const QList<qint64> &atNs) override;
    VkCompute *gpu() const override { return m_vk; }
    void presentGpuFrames(const QList<GpuFrame> &frames, const QList<qint64> &atNs) override;
    int takeShown() override { return m_shown.exchange(0); }
    void hideOverlay() override;
    // Window mode: draw nothing until setTarget() gets a window rect (also after it is minimized).
    void waitForTarget() { m_waiting = true; hideOverlay(); }
signals:
    void gpuFailed(); // from the present thread, once: nothing is drawn any more; this overlay and its device are done for
protected:
    bool event(QEvent *e) override;
    void resizeEvent(QResizeEvent *) override;
private:
    // --- GUI thread
    void ensureShown();
    bool releaseSurface(); // false: the present thread did not let go in time // stops presenting and drops the swapchain; blocks until done
    VkCompute *m_vk;
    bool m_waiting = false;
    QPointer<QScreen> m_fullScreen;
    // --- shared with the present thread (guarded by m_mx)
    std::mutex m_mx;
    std::condition_variable m_cv, m_doneCv;
    struct Timed { QImage img; GpuFrame tex; qint64 at; }; // one of the two
    void enqueue(std::deque<Timed> frames);
    std::deque<Timed> m_queue; // guarded by m_mx
    std::atomic<int> m_shown{0};
    bool m_hideWhenReleased = false; // guarded by m_mx
    quint64 m_batch = 0;       // guarded by m_mx: bumped by every presentFrames()
    quint64 m_presentId = 0;   // present thread only
    bool m_hasImage = false, m_represent = false, m_release = false, m_released = false, m_quit = false;
    VkSurfaceKHR m_surface = VK_NULL_HANDLE;
    QSize m_pixelSize;
    // --- present thread only
    void threadMain();
    bool ensureSwapchain(QSize px);
    void destroySwapchain();
    void idle();
    bool draw(const Timed *f);
    bool failGpu(); // false
    std::thread m_thread;
    PFN_vkCreateSwapchainKHR m_createSwapchain = nullptr;
    PFN_vkDestroySwapchainKHR m_destroySwapchain = nullptr;
    PFN_vkGetSwapchainImagesKHR m_getImages = nullptr;
    PFN_vkAcquireNextImageKHR m_acquire = nullptr;
    PFN_vkQueuePresentKHR m_present = nullptr;
    VkSurfaceKHR m_tSurface = VK_NULL_HANDLE; // surface the swapchain belongs to
    VkSwapchainKHR m_swapchain = VK_NULL_HANDLE;
    QList<VkImage> m_images;
    QList<VkSemaphore> m_rendered; // one per swapchain image
    VkExtent2D m_extent{};
    VkCommandPool m_pool = VK_NULL_HANDLE;
    static constexpr int kFrames = 2;
    VkCommandBuffer m_cb[kFrames]{};
    VkFence m_fence[kFrames]{};
    VkSemaphore m_acquired[kFrames]{};
    int m_frame = 0;
    bool m_gpuFailed = false; // a submit failed to enqueue: this frame's fence will never be signalled, stop waiting on it
    VkTexture m_tex;       // last uploaded frame (re-presented on moves/resizes)
    GpuFrame m_shownTex;   // the same when it came as a texture; else null and m_tex has it
    GpuFrame m_held[kFrames]; // what each submit reads, until its fence
    VkHostBuffer m_staging;
};
