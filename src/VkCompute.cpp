#include "VkCompute.h"
#include "SharedMemory.h"
#include <QCoreApplication>
#include <QFile>
#include <algorithm>
#include <cstring>
#include <unistd.h>

VkCompute::~VkCompute() {
    if (!m_dev) return;
    m_df->vkDeviceWaitIdle(m_dev);
    { // a frame still held somewhere is dead from here on
        QMutexLocker l(&m_frames->mx);
        m_frames->closed = true;
        for (VkTexture &t : m_frames->all) destroyTexture(t);
    }
    destroyPipeline(m_gain);
    destroyPipeline(m_compose);
    destroyPipeline(m_hud);
    destroyPipeline(m_downscale);
    destroyHostBuffer(m_readback);
    destroyHostBuffer(m_staging);
    if (m_pool) m_df->vkDestroyCommandPool(m_dev, m_pool, nullptr);
    m_df->vkDestroyDevice(m_dev, nullptr);
    m_inst.resetDeviceFunctions(m_dev);
}

bool VkCompute::init(QString *err) {
    m_inst.setApiVersion(QVersionNumber(1, 3));
    if (!m_inst.create()) { if (err) *err = QCoreApplication::translate("VkCompute", "Vulkan is not available."); return false; }
    QVulkanFunctions *f = m_inst.functions();
    uint32_t n = 0; f->vkEnumeratePhysicalDevices(m_inst.vkInstance(), &n, nullptr);
    QList<VkPhysicalDevice> pds(n); f->vkEnumeratePhysicalDevices(m_inst.vkInstance(), &n, pds.data());
    for (VkPhysicalDevice pd : pds) {
        VkPhysicalDeviceProperties p; f->vkGetPhysicalDeviceProperties(pd, &p);
        if (p.vendorID == 0x10DE || qEnvironmentVariableIsSet("LF_ANY_GPU")) { m_pd = pd; break; } // LF_ANY_GPU: the tests on a software Vulkan (CI)
    }
    if (!m_pd) { if (err) *err = QCoreApplication::translate("VkCompute", "No NVIDIA GPU found in Vulkan."); return false; }
    uint32_t qn = 0; f->vkGetPhysicalDeviceQueueFamilyProperties(m_pd, &qn, nullptr);
    QList<VkQueueFamilyProperties> qp(qn); f->vkGetPhysicalDeviceQueueFamilyProperties(m_pd, &qn, qp.data());
    for (m_family = 0; m_family < qn; m_family++)
        if ((qp[m_family].queueFlags & VK_QUEUE_GRAPHICS_BIT) && (qp[m_family].queueFlags & VK_QUEUE_COMPUTE_BIT)) break;
    if (m_family == qn) { if (err) *err = QCoreApplication::translate("VkCompute", "The GPU has no graphics queue."); return false; }

    const uint32_t nq = qMin(2u, qp[m_family].queueCount);
    const float prio[2] = {1, 1};
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, nullptr, 0, m_family, nq, prio};
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.synchronization2 = VK_TRUE;
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    f12.shaderFloat16 = VK_TRUE; f12.timelineSemaphore = VK_TRUE;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f12};
    f2.features.shaderStorageImageReadWithoutFormat = VK_TRUE; f2.features.shaderStorageImageWriteWithoutFormat = VK_TRUE;
    const char *ext[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME, VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME,
                         VK_EXT_EXTERNAL_MEMORY_DMA_BUF_EXTENSION_NAME, VK_EXT_IMAGE_DRM_FORMAT_MODIFIER_EXTENSION_NAME, VK_EXT_QUEUE_FAMILY_FOREIGN_EXTENSION_NAME};
    uint32_t ne = 0; f->vkEnumerateDeviceExtensionProperties(m_pd, nullptr, &ne, nullptr);
    QList<VkExtensionProperties> have(ne); f->vkEnumerateDeviceExtensionProperties(m_pd, nullptr, &ne, have.data());
    auto has = [&](const char *name) { return std::any_of(have.begin(), have.end(), [&](const VkExtensionProperties &e) { return !std::strcmp(e.extensionName, name); }); };
    const bool share = has(ext[2]), dmaBuf = share && std::all_of(ext + 3, ext + 6, has);
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2, 0, 1, &qci, 0, nullptr, dmaBuf ? 6u : share ? 3u : 2u, ext, nullptr};
    if (f->vkCreateDevice(m_pd, &dci, nullptr, &m_dev) != VK_SUCCESS) { if (err) *err = QCoreApplication::translate("VkCompute", "Could not create the Vulkan device."); return false; }
    m_df = m_inst.deviceFunctions(m_dev);
    auto gdpa = reinterpret_cast<PFN_vkGetDeviceProcAddr>(m_inst.getInstanceProcAddr("vkGetDeviceProcAddr"));
    pushDescriptors = reinterpret_cast<PFN_vkCmdPushDescriptorSetKHR>(gdpa(m_dev, "vkCmdPushDescriptorSetKHR"));
    if (share) m_getMemoryFd = reinterpret_cast<PFN_vkGetMemoryFdKHR>(gdpa(m_dev, "vkGetMemoryFdKHR"));
    if (dmaBuf) m_getFdProperties = reinterpret_cast<PFN_vkGetMemoryFdPropertiesKHR>(gdpa(m_dev, "vkGetMemoryFdPropertiesKHR"));
    m_df->vkGetDeviceQueue(m_dev, m_family, 0, &m_queue);
    m_df->vkGetDeviceQueue(m_dev, m_family, nq - 1, &m_presentQueue); // same queue when only one exists
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, m_family};
    return m_df->vkCreateCommandPool(m_dev, &pci, nullptr, &m_pool) == VK_SUCCESS;
}

uint32_t VkCompute::memoryType(uint32_t bits, VkMemoryPropertyFlags want) const {
    VkPhysicalDeviceMemoryProperties mp; m_inst.functions()->vkGetPhysicalDeviceMemoryProperties(m_pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return UINT32_MAX;
}

bool VkCompute::createTexture(VkTexture &t, QSize size, VkFormat format, VkImageUsageFlags extraUsage) {
    destroyTexture(t);
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, nullptr, 0, VK_IMAGE_TYPE_2D, format,
        {uint32_t(size.width()), uint32_t(size.height()), 1}, 1, 1, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | extraUsage,
        VK_SHARING_MODE_EXCLUSIVE, 0, nullptr, VK_IMAGE_LAYOUT_UNDEFINED};
    if (m_df->vkCreateImage(m_dev, &ci, nullptr, &t.image) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; m_df->vkGetImageMemoryRequirements(m_dev, t.image, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, mr.size, memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)};
    if (m_df->vkAllocateMemory(m_dev, &ai, nullptr, &t.mem) != VK_SUCCESS || m_df->vkBindImageMemory(m_dev, t.image, t.mem, 0) != VK_SUCCESS) { destroyTexture(t); return false; }
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, nullptr, 0, t.image, VK_IMAGE_VIEW_TYPE_2D, format, {}, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    if (m_df->vkCreateImageView(m_dev, &vi, nullptr, &t.view) != VK_SUCCESS) { destroyTexture(t); return false; }
    t.format = format; t.size = size;
    return runOnce([&](VkCommandBuffer cb) { barrier(cb, t.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL); });
}

void VkCompute::destroyTexture(VkTexture &t) {
    if (!m_dev) return;
    if (t.view) m_df->vkDestroyImageView(m_dev, t.view, nullptr);
    if (t.image) m_df->vkDestroyImage(m_dev, t.image, nullptr);
    if (t.mem) m_df->vkFreeMemory(m_dev, t.mem, nullptr);
    t = VkTexture{};
}

bool VkCompute::createHostBuffer(VkHostBuffer &b, VkDeviceSize size, bool cached) { return createBuffer(b, size, cached ? 2 : 1); }
bool VkCompute::createDeviceBuffer(VkHostBuffer &b, VkDeviceSize size) { return createBuffer(b, size, 0); }

// kind: 0 device-local (no ptr), 1 host-visible, 2 host-visible and cached when the card has it.
bool VkCompute::createBuffer(VkHostBuffer &b, VkDeviceSize size, int kind) {
    destroyHostBuffer(b);
    const bool cached = kind == 2;
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, nullptr, 0, size,
                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                          VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT};
    if (m_df->vkCreateBuffer(m_dev, &ci, nullptr, &b.buffer) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; m_df->vkGetBufferMemoryRequirements(m_dev, b.buffer, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr, mr.size,
                            memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)};
    // CPU reads from uncached (write-combined) memory run at a few hundred MB/s: readbacks want HOST_CACHED.
    const uint32_t cachedType = cached ? memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
                                                                         VK_MEMORY_PROPERTY_HOST_CACHED_BIT) : UINT32_MAX;
    if (cachedType != UINT32_MAX) ai.memoryTypeIndex = cachedType;
    if (kind == 0) ai.memoryTypeIndex = memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (m_df->vkAllocateMemory(m_dev, &ai, nullptr, &b.mem) != VK_SUCCESS || m_df->vkBindBufferMemory(m_dev, b.buffer, b.mem, 0) != VK_SUCCESS ||
        (kind != 0 && m_df->vkMapMemory(m_dev, b.mem, 0, size, 0, &b.ptr) != VK_SUCCESS)) { destroyHostBuffer(b); return false; }
    b.size = size;
    return true;
}

void VkCompute::destroyHostBuffer(VkHostBuffer &b) {
    if (!m_dev) return;
    if (b.buffer) m_df->vkDestroyBuffer(m_dev, b.buffer, nullptr);
    if (b.mem) m_df->vkFreeMemory(m_dev, b.mem, nullptr);
    b = VkHostBuffer{};
}

bool VkCompute::runOnce(const std::function<void(VkCommandBuffer)> &record) {
    VkFence fence;
    const VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr, 0};
    if (m_df->vkCreateFence(m_dev, &fi, nullptr, &fence) != VK_SUCCESS) return false;
    QMutexLocker lock(&m_queueMutex); // also guards m_pool: the overlay thread creates textures through here
    VkCommandBuffer cb;
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr, m_pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    if (m_df->vkAllocateCommandBuffers(m_dev, &ai, &cb) != VK_SUCCESS) { m_df->vkDestroyFence(m_dev, fence, nullptr); return false; }
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, nullptr};
    m_df->vkBeginCommandBuffer(cb, &bi);
    record(cb);
    m_df->vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO, nullptr, 0, nullptr, nullptr, 1, &cb, 0, nullptr};
    bool ok = m_df->vkQueueSubmit(m_queue, 1, &si, fence) == VK_SUCCESS;
    if (ok) { // not locked while waiting: with one queue, the overlay shows its frames in between
        lock.unlock();
        ok = m_df->vkWaitForFences(m_dev, 1, &fence, VK_TRUE, UINT64_MAX) == VK_SUCCESS;
        lock.relock();
    }
    m_df->vkDestroyFence(m_dev, fence, nullptr);
    m_df->vkFreeCommandBuffers(m_dev, m_pool, 1, &cb);
    return ok;
}

GpuFrame VkCompute::frame(QSize size) {
    VkTexture t;
    {
        QMutexLocker l(&m_frames->mx);
        QList<VkTexture> keep;
        for (VkTexture &i : m_frames->idle) {
            if (i.size == size) { keep << i; continue; }
            m_frames->all.removeIf([&](const VkTexture &a) { return a.image == i.image; }); // of an earlier size
            destroyTexture(i);
        }
        m_frames->idle = keep;
        if (!m_frames->idle.isEmpty()) t = m_frames->idle.takeLast();
    }
    if (!t.image) {
        if (!createTexture(t, size, VK_FORMAT_R8G8B8A8_UNORM)) { destroyTexture(t); return {}; }
        QMutexLocker l(&m_frames->mx);
        m_frames->all << t;
    }
    return GpuFrame(new VkTexture(t), [pool = m_frames](VkTexture *p) {
        QMutexLocker l(&pool->mx);
        if (!pool->closed) pool->idle << *p;
        delete p;
    });
}

bool VkCompute::createSharedBuffer(VkHostBuffer &b, VkDeviceSize size, SharedMemory &out) {
    destroyHostBuffer(b);
    if (!m_getMemoryFd) return false;
    auto props = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(m_inst.getInstanceProcAddr("vkGetPhysicalDeviceProperties2"));
    auto external = reinterpret_cast<PFN_vkGetPhysicalDeviceExternalBufferProperties>(m_inst.getInstanceProcAddr("vkGetPhysicalDeviceExternalBufferProperties"));
    if (!props || !external) return false;
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    const auto handle = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
    VkPhysicalDeviceExternalBufferInfo q{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO, nullptr, 0, usage, handle};
    VkExternalBufferProperties can{VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES};
    external(m_pd, &q, &can);
    const VkExternalMemoryFeatureFlags both = VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT | VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT;
    const VkExternalMemoryFeatureFlags has = can.externalMemoryProperties.externalMemoryFeatures;
    if ((has & both) != both || (has & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT)) return false;
    VkExternalMemoryBufferCreateInfo ext{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO, nullptr, handle};
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, &ext, 0, size, usage, VK_SHARING_MODE_EXCLUSIVE, 0, nullptr};
    if (m_df->vkCreateBuffer(m_dev, &ci, nullptr, &b.buffer) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; m_df->vkGetBufferMemoryRequirements(m_dev, b.buffer, &mr);
    VkExportMemoryAllocateInfo ex{VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO, nullptr, handle};
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &ex, mr.size, memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)};
    if (ai.memoryTypeIndex == UINT32_MAX || m_df->vkAllocateMemory(m_dev, &ai, nullptr, &b.mem) != VK_SUCCESS ||
        m_df->vkBindBufferMemory(m_dev, b.buffer, b.mem, 0) != VK_SUCCESS) { destroyHostBuffer(b); return false; }
    VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
    props(m_pd, &p2);
    VkMemoryGetFdInfoKHR get{VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR, nullptr, b.mem, handle};
    out = {-1, size, mr.size, ai.memoryTypeIndex};
    std::memcpy(out.uuid, id.deviceUUID, VK_UUID_SIZE);
    if (m_getMemoryFd(m_dev, &get, &out.fd) != VK_SUCCESS) { destroyHostBuffer(b); return false; }
    b.size = size;
    return true;
}

QList<quint64> VkCompute::dmaBufModifiers() const {
    QList<quint64> out;
    auto get = reinterpret_cast<PFN_vkGetPhysicalDeviceFormatProperties2>(const_cast<QVulkanInstance &>(m_inst).getInstanceProcAddr("vkGetPhysicalDeviceFormatProperties2"));
    if (!m_getFdProperties || !get) return out;
    VkDrmFormatModifierPropertiesListEXT l{VK_STRUCTURE_TYPE_DRM_FORMAT_MODIFIER_PROPERTIES_LIST_EXT};
    VkFormatProperties2 p{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &l};
    get(m_pd, VK_FORMAT_B8G8R8A8_UNORM, &p);
    QList<VkDrmFormatModifierPropertiesEXT> m(l.drmFormatModifierCount);
    l.pDrmFormatModifierProperties = m.data();
    get(m_pd, VK_FORMAT_B8G8R8A8_UNORM, &p);
    // not linear (0): that is what a compositor on another card would pick, and this one may not read it
    for (const auto &i : m)
        if (i.drmFormatModifierPlaneCount == 1 && (i.drmFormatModifierTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT) &&
            (i.drmFormatModifier || qEnvironmentVariableIsSet("LF_ANY_GPU"))) out << i.drmFormatModifier;
    return out;
}

bool VkCompute::importDmaBuf(VkTexture &t, QSize size, int fd, quint32 offset, quint32 stride, quint64 modifier) {
    destroyTexture(t);
    const auto handle = VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT;
    VkMemoryFdPropertiesKHR fp{VK_STRUCTURE_TYPE_MEMORY_FD_PROPERTIES_KHR};
    if (!m_getFdProperties || m_getFdProperties(m_dev, handle, fd, &fp) != VK_SUCCESS) return false;
    const VkSubresourceLayout plane{offset, 0, stride, 0, 0};
    VkImageDrmFormatModifierExplicitCreateInfoEXT mod{VK_STRUCTURE_TYPE_IMAGE_DRM_FORMAT_MODIFIER_EXPLICIT_CREATE_INFO_EXT, nullptr, modifier, 1, &plane};
    VkExternalMemoryImageCreateInfo ext{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO, &mod, handle};
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &ext, 0, VK_IMAGE_TYPE_2D, VK_FORMAT_B8G8R8A8_UNORM,
        {uint32_t(size.width()), uint32_t(size.height()), 1}, 1, 1, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_TILING_DRM_FORMAT_MODIFIER_EXT,
        VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_SHARING_MODE_EXCLUSIVE, 0, nullptr, VK_IMAGE_LAYOUT_UNDEFINED};
    if (m_df->vkCreateImage(m_dev, &ci, nullptr, &t.image) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; m_df->vkGetImageMemoryRequirements(m_dev, t.image, &mr);
    VkMemoryDedicatedAllocateInfo own{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO, nullptr, t.image};
    VkImportMemoryFdInfoKHR in{VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR, &own, handle, ::dup(fd)};
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &in, mr.size, memoryType(mr.memoryTypeBits & fp.memoryTypeBits, 0)};
    if (ai.memoryTypeIndex == UINT32_MAX || m_df->vkAllocateMemory(m_dev, &ai, nullptr, &t.mem) != VK_SUCCESS) { // else the fd is the driver's
        ::close(in.fd); destroyTexture(t); return false;
    }
    if (m_df->vkBindImageMemory(m_dev, t.image, t.mem, 0) != VK_SUCCESS) { destroyTexture(t); return false; }
    t.format = ci.format; t.size = size;
    return true;
}

void VkCompute::recordFromDmaBuf(VkCommandBuffer cb, const VkTexture &from, const VkTexture &to) {
    auto hand = [&](uint32_t a, uint32_t b) {
        VkImageMemoryBarrier m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, nullptr, 0, VK_ACCESS_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                               a, b, from.image, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
        m_df->vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &m);
    };
    const VkImageSubresourceLayers color{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    const VkOffset3D end{to.size.width(), to.size.height(), 1};
    const VkImageBlit r{color, {{0, 0, 0}, end}, color, {{0, 0, 0}, end}}; // a blit, not a copy: it swaps red and blue
    hand(VK_QUEUE_FAMILY_FOREIGN_EXT, m_family);
    m_df->vkCmdBlitImage(cb, from.image, VK_IMAGE_LAYOUT_GENERAL, to.image, VK_IMAGE_LAYOUT_GENERAL, 1, &r, VK_FILTER_NEAREST);
    hand(m_family, VK_QUEUE_FAMILY_FOREIGN_EXT);
    barrier(cb, to.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
}

static void handOver(QVulkanDeviceFunctions *df, VkCommandBuffer cb, const VkHostBuffer &b, uint32_t from, uint32_t to) {
    VkBufferMemoryBarrier m{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, nullptr, VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT,
                            from, to, b.buffer, 0, VK_WHOLE_SIZE};
    df->vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 1, &m, 0, nullptr);
}

void VkCompute::recordToShared(VkCommandBuffer cb, const VkTexture &t, const VkHostBuffer &b) {
    computeBarrier(cb);
    VkBufferImageCopy r{0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {uint32_t(t.size.width()), uint32_t(t.size.height()), 1}};
    m_df->vkCmdCopyImageToBuffer(cb, t.image, VK_IMAGE_LAYOUT_GENERAL, b.buffer, 1, &r);
    handOver(m_df, cb, b, m_family, VK_QUEUE_FAMILY_EXTERNAL);
}

void VkCompute::recordFromShared(VkCommandBuffer cb, const VkHostBuffer &b, const VkTexture &t) {
    handOver(m_df, cb, b, VK_QUEUE_FAMILY_EXTERNAL, m_family);
    computeBarrier(cb);
    VkBufferImageCopy r{0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {uint32_t(t.size.width()), uint32_t(t.size.height()), 1}};
    m_df->vkCmdCopyBufferToImage(cb, b.buffer, t.image, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
    barrier(cb, t.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
}

void VkCompute::copy(VkCommandBuffer cb, const VkTexture &from, const VkTexture &to) {
    barrier(cb, from.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
    const VkImageSubresourceLayers color{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    VkImageCopy r{color, {0, 0, 0}, color, {0, 0, 0}, {uint32_t(to.size.width()), uint32_t(to.size.height()), 1}};
    m_df->vkCmdCopyImage(cb, from.image, VK_IMAGE_LAYOUT_GENERAL, to.image, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
    barrier(cb, to.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
}

void VkCompute::drawHud(VkCommandBuffer cb, const VkTexture &frame, const VkTexture &hud, QPoint at) {
    if (!m_hud.pipeline) {
        QList<VkDescriptorSetLayoutBinding> b;
        for (uint32_t i = 0; i < 2; i++) b << VkDescriptorSetLayoutBinding{i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        if (!createPipeline(m_hud, "hud", b, 8)) return;
    }
    VkDescriptorImageInfo ii[2] = {{VK_NULL_HANDLE, frame.view, VK_IMAGE_LAYOUT_GENERAL}, {VK_NULL_HANDLE, hud.view, VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet w[2];
    for (uint32_t i = 0; i < 2; i++) w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &ii[i], nullptr, nullptr};
    const int32_t pc[2] = {at.x(), at.y()};
    computeBarrier(cb);
    m_df->vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_hud.pipeline);
    pushDescriptors(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_hud.layout, 0, 2, w);
    m_df->vkCmdPushConstants(cb, m_hud.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pc, pc);
    m_df->vkCmdDispatch(cb, uint32_t(hud.size.width() + 7) / 8, uint32_t(hud.size.height() + 7) / 8, 1);
}

bool VkCompute::stageUpload(const QImage &in, VkTexture &t) {
    const QImage rgba = in.format() == QImage::Format_RGBA8888 ? in : in.convertToFormat(QImage::Format_RGBA8888);
    // another 4-byte format of this size (RG16F, R32UI) takes the bytes as they are
    if (t.size != rgba.size() || (t.format != VK_FORMAT_R8G8B8A8_UNORM && t.format != VK_FORMAT_R16G16_SFLOAT && t.format != VK_FORMAT_R32_UINT))
        if (!createTexture(t, rgba.size(), VK_FORMAT_R8G8B8A8_UNORM)) return false;
    const VkDeviceSize bytes = VkDeviceSize(rgba.width()) * rgba.height() * 4;
    if (m_staging.size < bytes && !createHostBuffer(m_staging, bytes)) return false;
    for (int y = 0; y < rgba.height(); y++)
        std::memcpy(static_cast<uchar *>(m_staging.ptr) + size_t(y) * rgba.width() * 4, rgba.constScanLine(y), size_t(rgba.width()) * 4);
    return true;
}

void VkCompute::recordUpload(VkCommandBuffer cb, const VkTexture &t) {
    barrier(cb, t.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkBufferImageCopy r{0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {uint32_t(t.size.width()), uint32_t(t.size.height()), 1}};
    m_df->vkCmdCopyBufferToImage(cb, m_staging.buffer, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    barrier(cb, t.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
}

bool VkCompute::upload(const QImage &in, VkTexture &t) {
    return stageUpload(in, t) && runOnce([&](VkCommandBuffer cb) { recordUpload(cb, t); });
}

void VkCompute::barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, nullptr, VK_ACCESS_MEMORY_WRITE_BIT,
        VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, from, to, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED,
        img, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    m_df->vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
}

void VkCompute::computeBarrier(VkCommandBuffer cb) {
    VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
                      VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT};
    m_df->vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
                               VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &b, 0, nullptr, 0, nullptr);
}

static int bytesPerPixel(VkFormat f) {
    return f == VK_FORMAT_R16G16_SFLOAT || f == VK_FORMAT_R8G8B8A8_UNORM || f == VK_FORMAT_R32_UINT ? 4 : 0;
}

bool VkCompute::recordDownload(VkCommandBuffer cb, const VkTexture &t, VkHostBuffer *dst) {
    const int bpp = bytesPerPixel(t.format);
    if (!bpp) return false;
    const VkDeviceSize bytes = VkDeviceSize(t.size.width()) * t.size.height() * bpp;
    VkHostBuffer &b = dst ? *dst : m_readback; // kept: allocating several MB per frame costs more than the copy
    if (b.size < bytes && !createHostBuffer(b, bytes, true)) return false;
    computeBarrier(cb);
    VkBufferImageCopy r{0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {uint32_t(t.size.width()), uint32_t(t.size.height()), 1}};
    m_df->vkCmdCopyImageToBuffer(cb, t.image, VK_IMAGE_LAYOUT_GENERAL, b.buffer, 1, &r);
    return true;
}

QByteArray VkCompute::readback(const VkTexture &t, const VkHostBuffer *src) const {
    return QByteArray(static_cast<const char *>((src ? *src : m_readback).ptr), qsizetype(t.size.width()) * t.size.height() * bytesPerPixel(t.format));
}

QImage VkCompute::readbackImage(const VkTexture &t, const VkHostBuffer *src) const {
    if (t.format != VK_FORMAT_R8G8B8A8_UNORM) return {};
    const auto *p = static_cast<const uchar *>((src ? *src : m_readback).ptr);
    QImage img(t.size, QImage::Format_RGBA8888);
    for (int y = 0; y < img.height(); y++) std::memcpy(img.scanLine(y), p + qsizetype(y) * img.width() * 4, size_t(img.width()) * 4);
    return img;
}

QByteArray VkCompute::downloadRaw(const VkTexture &t) {
    bool recorded = false;
    if (!runOnce([&](VkCommandBuffer cb) { recorded = recordDownload(cb, t); }) || !recorded) return {};
    return readback(t);
}

QImage VkCompute::download(const VkTexture &t) {
    bool recorded = false;
    if (!runOnce([&](VkCommandBuffer cb) { recorded = recordDownload(cb, t); }) || !recorded) return {};
    return readbackImage(t);
}

bool VkCompute::createPipeline(Pipeline &p, const QString &name, const QList<VkDescriptorSetLayoutBinding> &bindings, uint32_t pushBytes) {
    QFile f(":/spv/" + name + ".spv");
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QByteArray code = f.readAll();
    VkDescriptorSetLayoutCreateInfo sci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, nullptr,
                                        VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR, uint32_t(bindings.size()), bindings.data()};
    if (m_df->vkCreateDescriptorSetLayout(m_dev, &sci, nullptr, &p.set) != VK_SUCCESS) return false;
    VkPushConstantRange pc{VK_SHADER_STAGE_COMPUTE_BIT, 0, pushBytes};
    VkPipelineLayoutCreateInfo lci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr, 0, 1, &p.set, pushBytes ? 1u : 0u, &pc};
    if (m_df->vkCreatePipelineLayout(m_dev, &lci, nullptr, &p.layout) != VK_SUCCESS) return false;
    VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr, 0, size_t(code.size()), reinterpret_cast<const uint32_t *>(code.constData())};
    VkShaderModule mod;
    if (m_df->vkCreateShaderModule(m_dev, &mci, nullptr, &mod) != VK_SUCCESS) return false;
    VkComputePipelineCreateInfo pci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, nullptr, 0,
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, mod, "main", nullptr}, p.layout, VK_NULL_HANDLE, 0};
    const bool ok = m_df->vkCreateComputePipelines(m_dev, VK_NULL_HANDLE, 1, &pci, nullptr, &p.pipeline) == VK_SUCCESS;
    m_df->vkDestroyShaderModule(m_dev, mod, nullptr);
    return ok;
}

void VkCompute::destroyPipeline(Pipeline &p) {
    if (!m_dev) return;
    if (p.pipeline) m_df->vkDestroyPipeline(m_dev, p.pipeline, nullptr);
    if (p.layout) m_df->vkDestroyPipelineLayout(m_dev, p.layout, nullptr);
    if (p.set) m_df->vkDestroyDescriptorSetLayout(m_dev, p.set, nullptr);
    p = Pipeline{};
}

void VkCompute::applyGain(VkCommandBuffer cb, const VkTexture &in, const VkTexture &net, const VkTexture &out, float gain) {
    if (!m_gain.pipeline) {
        QList<VkDescriptorSetLayoutBinding> b;
        for (uint32_t i = 0; i < 3; i++) b << VkDescriptorSetLayoutBinding{i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        if (!createPipeline(m_gain, "gain", b, sizeof(float))) return;
    }
    VkDescriptorImageInfo ii[3] = {{VK_NULL_HANDLE, in.view, VK_IMAGE_LAYOUT_GENERAL}, {VK_NULL_HANDLE, net.view, VK_IMAGE_LAYOUT_GENERAL},
                                   {VK_NULL_HANDLE, out.view, VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet w[3];
    for (uint32_t i = 0; i < 3; i++) w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &ii[i], nullptr, nullptr};
    computeBarrier(cb);
    m_df->vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_gain.pipeline);
    pushDescriptors(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_gain.layout, 0, 3, w);
    m_df->vkCmdPushConstants(cb, m_gain.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(float), &gain);
    m_df->vkCmdDispatch(cb, uint32_t(out.size.width() + 7) / 8, uint32_t(out.size.height() + 7) / 8, 1);
}

void VkCompute::compose(VkCommandBuffer cb, const VkTexture &base, const VkTexture &after, const VkTexture &before, const VkTexture &out, float amount) {
    if (!m_compose.pipeline) {
        QList<VkDescriptorSetLayoutBinding> b;
        for (uint32_t i = 0; i < 4; i++) b << VkDescriptorSetLayoutBinding{i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        if (!createPipeline(m_compose, "compose", b, sizeof(float))) return;
    }
    const VkTexture *tex[4] = {&base, &after, &before, &out};
    VkDescriptorImageInfo ii[4]; VkWriteDescriptorSet w[4];
    for (uint32_t i = 0; i < 4; i++) {
        ii[i] = {VK_NULL_HANDLE, tex[i]->view, VK_IMAGE_LAYOUT_GENERAL};
        w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &ii[i], nullptr, nullptr};
    }
    computeBarrier(cb);
    m_df->vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_compose.pipeline);
    pushDescriptors(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_compose.layout, 0, 4, w);
    m_df->vkCmdPushConstants(cb, m_compose.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(float), &amount);
    m_df->vkCmdDispatch(cb, uint32_t(out.size.width() + 7) / 8, uint32_t(out.size.height() + 7) / 8, 1);
}

void VkCompute::downscale(VkCommandBuffer cb, const VkTexture &in, const VkTexture &steady, const VkTexture *jit, QPointF jitter) {
    if (!m_downscale.pipeline) {
        QList<VkDescriptorSetLayoutBinding> b;
        for (uint32_t i = 0; i < 3; i++) b << VkDescriptorSetLayoutBinding{i, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        if (!createPipeline(m_downscale, "downscale", b, 12)) return;
    }
    const VkTexture &j = jit ? *jit : steady; // bound but not written without jitter
    VkDescriptorImageInfo ii[3] = {{VK_NULL_HANDLE, in.view, VK_IMAGE_LAYOUT_GENERAL}, {VK_NULL_HANDLE, steady.view, VK_IMAGE_LAYOUT_GENERAL},
                                   {VK_NULL_HANDLE, j.view, VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet w[3];
    for (uint32_t i = 0; i < 3; i++) w[i] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, nullptr, VK_NULL_HANDLE, i, 0, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, &ii[i], nullptr, nullptr};
    struct { float x, y; int32_t jittered; } pc{float(jitter.x()), float(jitter.y()), jit ? 1 : 0};
    computeBarrier(cb);
    m_df->vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_downscale.pipeline);
    pushDescriptors(cb, VK_PIPELINE_BIND_POINT_COMPUTE, m_downscale.layout, 0, 3, w);
    m_df->vkCmdPushConstants(cb, m_downscale.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pc, &pc);
    m_df->vkCmdDispatch(cb, uint32_t(steady.size.width() + 7) / 8, uint32_t(steady.size.height() + 7) / 8, 1);
    computeBarrier(cb);
}
