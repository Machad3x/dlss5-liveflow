#include "Overlay.h"
#include <LayerShellQt/Window>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QPlatformSurfaceEvent>
#include <QScreen>
#include <chrono>
#include <cstring>

Q_LOGGING_CATEGORY(lcOverlay, "lf.overlay", QtWarningMsg)

// Fence waits get a deadline: a submit that failed to enqueue leaves its fence unsignalled for-
// ever, and an unbounded wait would freeze the present thread — and app shutdown — instead of failing.
static constexpr uint64_t kFenceTimeoutNs = 2'000'000'000ULL; // 2s: the GPU work awaited here is milliseconds

Overlay::Overlay(VkCompute *vk) : m_vk(vk) {
    setSurfaceType(QSurface::VulkanSurface);
    setVulkanInstance(vk->instance());
    setFlags(Qt::FramelessWindowHint | Qt::WindowTransparentForInput); // empty input region: clicks go through
    auto *ls = LayerShellQt::Window::get(this);
    ls->setLayer(LayerShellQt::Window::LayerOverlay);
    ls->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    ls->setExclusiveZone(-1); // ignore panels: position relative to the whole output
    ls->setScope("dlss5-liveflow-overlay");
    ls->setActivateOnShow(false);
    setTarget({});

    auto *df = m_vk->df(); VkDevice dev = m_vk->device();
    auto gdpa = reinterpret_cast<PFN_vkGetDeviceProcAddr>(vk->instance()->getInstanceProcAddr("vkGetDeviceProcAddr"));
    m_createSwapchain = reinterpret_cast<PFN_vkCreateSwapchainKHR>(gdpa(dev, "vkCreateSwapchainKHR"));
    m_destroySwapchain = reinterpret_cast<PFN_vkDestroySwapchainKHR>(gdpa(dev, "vkDestroySwapchainKHR"));
    m_getImages = reinterpret_cast<PFN_vkGetSwapchainImagesKHR>(gdpa(dev, "vkGetSwapchainImagesKHR"));
    m_acquire = reinterpret_cast<PFN_vkAcquireNextImageKHR>(gdpa(dev, "vkAcquireNextImageKHR"));
    m_present = reinterpret_cast<PFN_vkQueuePresentKHR>(gdpa(dev, "vkQueuePresentKHR"));
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, m_vk->family()};
    df->vkCreateCommandPool(dev, &pci, nullptr, &m_pool);
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, m_pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, kFrames};
    df->vkAllocateCommandBuffers(dev, &ai, m_cb);
    for (int i = 0; i < kFrames; i++) {
        VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, VK_FENCE_CREATE_SIGNALED_BIT};
        df->vkCreateFence(dev, &fi, nullptr, &m_fence[i]);
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, nullptr, 0};
        df->vkCreateSemaphore(dev, &si, nullptr, &m_acquired[i]);
    }
    m_thread = std::thread([this] { threadMain(); });
}

Overlay::~Overlay() {
    releaseSurface();
    { std::lock_guard l(m_mx); m_quit = true; }
    m_cv.notify_all();
    m_thread.join();
    auto *df = m_vk->df(); VkDevice dev = m_vk->device();
    idle();
    m_vk->destroyTexture(m_tex);
    m_vk->destroyHostBuffer(m_staging);
    for (int i = 0; i < kFrames; i++) { df->vkDestroyFence(dev, m_fence[i], nullptr); df->vkDestroySemaphore(dev, m_acquired[i], nullptr); }
    df->vkDestroyCommandPool(dev, m_pool, nullptr);
}

// ------------------------------------------------------------------ GUI thread

void Overlay::setFullScreen(QScreen *screen) {
    m_fullScreen = screen;
    setTarget({});
}

void Overlay::setTarget(QRect r) {
    qCDebug(lcOverlay) << "setTarget" << r;
    m_waiting = false;
    auto *ls = LayerShellQt::Window::get(this);
    using A = LayerShellQt::Window;
    QScreen *scr = r.isEmpty() ? (m_fullScreen ? m_fullScreen.data() : QGuiApplication::primaryScreen()) : QGuiApplication::screenAt(r.center());
    if (!scr) scr = QGuiApplication::primaryScreen();
    ls->setScreen(scr);
    if (r.isEmpty()) {
        ls->setAnchors(A::Anchors(A::AnchorTop | A::AnchorBottom | A::AnchorLeft | A::AnchorRight));
        ls->setMargins({});
        ls->setDesiredSize({0, 0});
    } else {
        const QRect s = scr->geometry();
        ls->setAnchors(A::Anchors(A::AnchorTop | A::AnchorLeft));
        ls->setMargins(QMargins(r.x() - s.x(), r.y() - s.y(), 0, 0));
        ls->setDesiredSize(r.size());
        resize(r.size());
    }
    // The new position/size only takes effect with the next commit: re-present the last frame
    // instead of waiting for the capture (a still window sends none).
    if (isVisible()) {
        { std::lock_guard l(m_mx); m_represent = true; m_pixelSize = size() * devicePixelRatio(); }
        m_cv.notify_one();
    }
}

void Overlay::resizeEvent(QResizeEvent *) {
    { std::lock_guard l(m_mx); m_pixelSize = size() * devicePixelRatio(); }
}

void Overlay::ensureShown() {
    if (!isVisible()) show();
    std::lock_guard l(m_mx);
    m_hideWhenReleased = false;
    if (!m_surface) m_surface = QVulkanInstance::surfaceForWindow(this);
    m_pixelSize = size() * devicePixelRatio();
}

void Overlay::presentImage(const QImage &rgba) { presentFrames({rgba}, {0}); }

void Overlay::presentFrames(const QList<QImage> &frames, const QList<qint64> &atNs) {
    std::deque<Timed> q;
    for (int i = 0; i < frames.size(); i++)
        if (!frames[i].isNull())
            q.push_back({frames[i].format() == QImage::Format_RGBA8888 ? frames[i] : frames[i].convertToFormat(QImage::Format_RGBA8888), {}, atNs.value(i)});
    enqueue(std::move(q));
}

void Overlay::presentGpuFrames(const QList<GpuFrame> &frames, const QList<qint64> &atNs) {
    std::deque<Timed> q;
    for (int i = 0; i < frames.size(); i++)
        if (frames[i]) q.push_back({{}, frames[i], atNs.value(i)});
    enqueue(std::move(q));
}

void Overlay::enqueue(std::deque<Timed> frames) {
    if (m_waiting || frames.empty()) return;
    ensureShown();
    {
        std::lock_guard l(m_mx);
        m_batch++;
        m_queue = std::move(frames); // those of an older interval still waiting are stale now
        m_hasImage = true;
    }
    m_cv.notify_one();
}

bool Overlay::releaseSurface() {
    std::unique_lock l(m_mx);
    if (!m_surface && !m_swapchain) return true;
    m_release = true; m_released = false; m_hasImage = false; m_represent = false;
    m_cv.notify_one();
    // The present thread may sit in vkQueuePresentKHR until the compositor answers; this thread
    // keeps nothing it needs, so waiting here is safe as long as Wayland events still flow elsewhere.
    const bool released = m_doneCv.wait_for(l, std::chrono::seconds(3), [this] { return m_released; });
    if (!released) qCWarning(lcOverlay) << "present thread did not release the swapchain in time";
    m_surface = VK_NULL_HANDLE;
    return released;
}

void Overlay::hideOverlay() {
    qCDebug(lcOverlay) << "hide visible=" << isVisible();
    if (!isVisible()) return;
    if (releaseSurface()) { hide(); return; }
    // The present thread still holds the swapchain: hiding now would destroy the surface under it.
    // It hides the window once it lets go (unless a new image showed the overlay again meanwhile).
    std::lock_guard l(m_mx);
    m_hideWhenReleased = true;
}

bool Overlay::event(QEvent *e) {
    // The VkSurfaceKHR dies with the platform window: the swapchain must go first.
    if (e->type() == QEvent::PlatformSurface &&
        static_cast<QPlatformSurfaceEvent *>(e)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed)
        releaseSurface();
    return QWindow::event(e);
}

// ------------------------------------------------------------------ present thread

// Waits for this overlay's own GPU work only: vkDeviceWaitIdle would need every queue locked.
void Overlay::idle() {
    m_vk->df()->vkWaitForFences(m_vk->device(), kFrames, m_fence, VK_TRUE, kFenceTimeoutNs);
    std::unique_lock<QMutex> shared;
    if (m_vk->presentQueue() == m_vk->queue()) shared = std::unique_lock<QMutex>(m_vk->queueMutex()); // one-queue GPUs
    m_vk->df()->vkQueueWaitIdle(m_vk->presentQueue());
}

void Overlay::threadMain() {
    for (;;) {
        Timed next; bool haveImg = false; QSize px; VkSurfaceKHR surface;
        {
            std::unique_lock l(m_mx);
            m_cv.wait(l, [this] { return m_quit || m_release || m_hasImage || m_represent; });
            if (m_release) {
                l.unlock();
                idle();
                destroySwapchain();
                l.lock();
                m_release = false; m_released = true;
                m_doneCv.notify_all();
                if (m_hideWhenReleased)
                    QMetaObject::invokeMethod(this, [this] {
                        std::unique_lock g(m_mx);
                        if (!m_hideWhenReleased) return;
                        m_hideWhenReleased = false;
                        g.unlock();
                        hide();
                    }, Qt::QueuedConnection);
                continue;
            }
            if (m_quit) return;
            if (m_hasImage) {
                // pacing: sleep until the front frame's instant; a new batch or a release wakes us early
                const qint64 at = m_queue.front().at;
                const auto tp = std::chrono::steady_clock::time_point(std::chrono::nanoseconds(at));
                if (at > 0 && std::chrono::steady_clock::now() < tp) {
                    const quint64 batch = m_batch;
                    m_cv.wait_until(l, tp, [&] { return m_quit || m_release || m_batch != batch; });
                    continue;
                }
                // the one after it is due as well: this one would be replaced before anyone sees it
                while (m_queue.size() > 1 && m_queue[1].at > 0 && std::chrono::steady_clock::now().time_since_epoch().count() >= m_queue[1].at) m_queue.pop_front();
                next = std::move(m_queue.front()); m_queue.pop_front(); haveImg = true;
                m_hasImage = !m_queue.empty();
                qCDebug(lcOverlay) << "present id" << ++m_presentId << "late_us" << (at > 0 ? (std::chrono::steady_clock::now().time_since_epoch().count() - at) / 1000 : 0);
            }
            m_represent = false;
            px = m_pixelSize; surface = m_surface;
        }
        if (!surface) continue;
        if (surface != m_tSurface) { destroySwapchain(); m_tSurface = surface; }
        if (!ensureSwapchain(px)) continue;
        if (!haveImg && !m_tex.image && !m_shownTex) continue;
        if (draw(haveImg ? &next : nullptr) && haveImg) m_shown++;
    }
}

void Overlay::destroySwapchain() {
    auto *df = m_vk->df(); VkDevice dev = m_vk->device();
    for (VkSemaphore s : m_rendered) df->vkDestroySemaphore(dev, s, nullptr);
    m_rendered.clear(); m_images.clear();
    if (m_swapchain) { m_destroySwapchain(dev, m_swapchain, nullptr); m_swapchain = VK_NULL_HANDLE; }
    m_tSurface = VK_NULL_HANDLE; // owned by QVulkanInstance, released with the platform window
    m_extent = {};
}

bool Overlay::ensureSwapchain(QSize px) {
    if (px.isEmpty()) return false;
    if (m_swapchain && px == QSize(int(m_extent.width), int(m_extent.height))) return true;
    auto *df = m_vk->df(); VkDevice dev = m_vk->device(); VkPhysicalDevice pd = m_vk->physicalDevice();
    QVulkanInstance *inst = m_vk->instance();
    auto getCaps = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR>(inst->getInstanceProcAddr("vkGetPhysicalDeviceSurfaceCapabilitiesKHR"));
    auto getFormats = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceFormatsKHR>(inst->getInstanceProcAddr("vkGetPhysicalDeviceSurfaceFormatsKHR"));
    auto getSupport = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceSupportKHR>(inst->getInstanceProcAddr("vkGetPhysicalDeviceSurfaceSupportKHR"));
    auto getModes = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfacePresentModesKHR>(inst->getInstanceProcAddr("vkGetPhysicalDeviceSurfacePresentModesKHR"));
    VkBool32 supported = VK_FALSE; getSupport(pd, m_vk->family(), m_tSurface, &supported);
    if (!supported) return false;
    VkSurfaceCapabilitiesKHR caps; getCaps(pd, m_tSurface, &caps);
    uint32_t nf = 0; getFormats(pd, m_tSurface, &nf, nullptr);
    QList<VkSurfaceFormatKHR> formats(nf); getFormats(pd, m_tSurface, &nf, formats.data());
    VkSurfaceFormatKHR fmt = formats.value(0);
    for (const auto &sf : formats)
        if ((sf.format == VK_FORMAT_B8G8R8A8_UNORM || sf.format == VK_FORMAT_R8G8B8A8_UNORM) && sf.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { fmt = sf; break; }
    VkExtent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) extent = {uint32_t(px.width()), uint32_t(px.height())};
    if (!extent.width || !extent.height) return false;
    qCDebug(lcOverlay) << "swapchain (re)create" << extent.width << extent.height;
    idle();
    for (VkSemaphore s : m_rendered) df->vkDestroySemaphore(dev, s, nullptr);
    m_rendered.clear();
    VkSwapchainKHR old = m_swapchain;
    VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    ci.surface = m_tSurface;
    ci.minImageCount = qMax(3u, caps.minImageCount);
    if (caps.maxImageCount) ci.minImageCount = qMin(ci.minImageCount, caps.maxImageCount);
    ci.imageFormat = fmt.format; ci.imageColorSpace = fmt.colorSpace; ci.imageExtent = extent; ci.imageArrayLayers = 1;
    ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
    ci.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR) ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    uint32_t nm = 0; getModes(pd, m_tSurface, &nm, nullptr); QList<VkPresentModeKHR> modes(nm); getModes(pd, m_tSurface, &nm, modes.data());
    ci.presentMode = modes.contains(VK_PRESENT_MODE_MAILBOX_KHR) ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_FIFO_KHR; // newest frame wins
    ci.clipped = VK_TRUE; ci.oldSwapchain = old;
    if (m_createSwapchain(dev, &ci, nullptr, &m_swapchain) != VK_SUCCESS) { m_swapchain = VK_NULL_HANDLE; if (old) m_destroySwapchain(dev, old, nullptr); return false; }
    if (old) m_destroySwapchain(dev, old, nullptr);
    uint32_t ni = 0; m_getImages(dev, m_swapchain, &ni, nullptr);
    m_images.resize(ni); m_getImages(dev, m_swapchain, &ni, m_images.data());
    for (uint32_t i = 0; i < ni; i++) {
        VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, nullptr, 0}; VkSemaphore s;
        df->vkCreateSemaphore(dev, &si, nullptr, &s); m_rendered << s;
    }
    m_extent = extent;
    return true;
}

bool Overlay::failGpu() {
    if (!m_gpuFailed) emit gpuFailed();
    m_gpuFailed = true;
    return false;
}

// Blits the last frame to the next swapchain image: `f` when given (an image goes into m_tex first), in one submit.
bool Overlay::draw(const Timed *f) {
    const QImage *img = f && !f->tex ? &f->img : nullptr;
    if (m_gpuFailed) return false; // a past submit left the fences/semaphores out of sync: stop touching them
    auto *df = m_vk->df(); VkDevice dev = m_vk->device();
    const int fi = m_frame; m_frame = (m_frame + 1) % kFrames;
    if (df->vkWaitForFences(dev, 1, &m_fence[fi], VK_TRUE, kFenceTimeoutNs) != VK_SUCCESS) return failGpu();
    m_held[fi].reset();
    if (f) m_shownTex = f->tex;
    if (img) {
        if (m_tex.size != img->size()) {
            idle(); // the other frame may still read m_tex
            if (!m_vk->createTexture(m_tex, img->size(), VK_FORMAT_R8G8B8A8_UNORM)) return false;
        }
        const VkDeviceSize bytes = VkDeviceSize(img->width()) * img->height() * 4;
        if (m_staging.size < bytes) { idle(); if (!m_vk->createHostBuffer(m_staging, bytes)) return false; }
        if (df->vkWaitForFences(dev, kFrames, m_fence, VK_TRUE, kFenceTimeoutNs) != VK_SUCCESS) return failGpu(); // staging is single-buffered
        for (int y = 0; y < img->height(); y++)
            std::memcpy(static_cast<uchar *>(m_staging.ptr) + size_t(y) * img->width() * 4, img->constScanLine(y), size_t(img->width()) * 4);
    }
    uint32_t idx = 0;
    VkResult r = m_acquire(dev, m_swapchain, UINT64_MAX, m_acquired[fi], VK_NULL_HANDLE, &idx);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { destroySwapchain(); return false; }
    if (r == VK_ERROR_DEVICE_LOST) return failGpu();
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false;
    df->vkResetFences(dev, 1, &m_fence[fi]);
    VkCommandBuffer cb = m_cb[fi];
    df->vkResetCommandBuffer(cb, 0);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr};
    df->vkBeginCommandBuffer(cb, &bi);
    if (img) {
        m_vk->barrier(cb, m_tex.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy c{0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {uint32_t(img->width()), uint32_t(img->height()), 1}};
        df->vkCmdCopyBufferToImage(cb, m_staging.buffer, m_tex.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        m_vk->barrier(cb, m_tex.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
    }
    m_vk->barrier(cb, m_images[idx], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkTexture &src = m_shownTex ? *m_shownTex : m_tex;
    if (m_shownTex) { m_held[fi] = m_shownTex; m_vk->barrier(cb, src.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL); } // written on the other queue
    VkImageBlit blit{{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {{0, 0, 0}, {src.size.width(), src.size.height(), 1}},
                     {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {{0, 0, 0}, {int32_t(m_extent.width), int32_t(m_extent.height), 1}}};
    df->vkCmdBlitImage(cb, src.image, VK_IMAGE_LAYOUT_GENERAL, m_images[idx], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
    m_vk->barrier(cb, m_images[idx], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    df->vkEndCommandBuffer(cb);
    const VkPipelineStageFlags wait = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO, nullptr, 1, &m_acquired[fi], &wait, 1, &cb, 1, &m_rendered[idx]};
    VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, nullptr, 1, &m_rendered[idx], 1, &m_swapchain, &idx, nullptr};
    // A GPU with one queue in the family shares it with the GUI thread: lock it then (a blocked
    // present can stall GUI-thread GPU work on such a GPU; with two queues nothing is shared).
    std::unique_lock<QMutex> shared;
    if (m_vk->presentQueue() == m_vk->queue()) shared = std::unique_lock<QMutex>(m_vk->queueMutex());
    if (df->vkQueueSubmit(m_vk->presentQueue(), 1, &si, m_fence[fi]) != VK_SUCCESS) return failGpu();
    r = m_present(m_vk->presentQueue(), &pi);
    shared = {};
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { destroySwapchain(); return false; }
    if (r == VK_ERROR_DEVICE_LOST) return failGpu();
    return r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR;
}
