#include "AnrDevice.h"
#include "SharedMemory.h"
#include <QCoreApplication>
#include <QFile>
#include <clocale>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <vector>

QRecursiveMutex &AnrDevice::mutex() { static QRecursiveMutex m; return m; }

std::shared_ptr<AnrDevice> AnrDevice::open(const QString &dir, VkCompute *app, QString *why) {
    const QMutexLocker lock(&mutex());
    std::shared_ptr<AnrDevice> d(new AnrDevice);
    d->m_app = app;
    return d->init(dir, why) ? d : nullptr;
}

AnrDevice::~AnrDevice() {
    const QMutexLocker lock(&mutex());
    if (m_dev) vkDeviceWaitIdle(m_dev);
    if (m_ctx) m_api.shutdown(m_ctx);
    if (m_pool) vkDestroyCommandPool(m_dev, m_pool, nullptr);
    if (m_dev) vkDestroyDevice(m_dev, nullptr);
    if (m_inst) vkDestroyInstance(m_inst, nullptr);
    if (m_lib) dlclose(m_lib);
}

bool AnrDevice::init(const QString &dir, QString *why) {
    auto fail = [&](const QString &m) { if (why) *why = m; return false; };
    // ANR 0.2.1 reads and writes the numbers of its files with the C library's, which Qt set to the user's locale: with a
    // decimal comma Frame Generation does not start ("the program has no phase 0.5"). Qt itself does not use this one.
    std::setlocale(LC_NUMERIC, "C");
    m_dir = QFile::encodeName(dir);
    m_lib = dlopen((m_dir + "/libanr.so").constData(), RTLD_NOW | RTLD_LOCAL);
    if (!m_lib) return fail(QString::fromLocal8Bit(dlerror()));
    const auto get = reinterpret_cast<anr::GetInterface>(dlsym(m_lib, "anrGetInterface"));
    if (!get || get(anr::kApiVersion, &m_api) != 0)
        return fail(QCoreApplication::translate("Anr", "This ANR version does not work with the app."));

    anr::ExtensionQuery q;
    q.features = anr::BitSr | anr::BitFg;
    q.assetDir = m_dir.constData();
    anr::ExtensionList ex;
    m_api.requiredExtensions(&q, &ex); // before there is an instance: what the instance needs
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    ai.pApplicationName = "dlss5-liveflow ANR", ai.apiVersion = VK_API_VERSION_1_3;
    std::vector<const char *> iext(ex.instanceRequired, ex.instanceRequired + ex.instanceRequiredCount);
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &ai, ici.enabledExtensionCount = uint32_t(iext.size()), ici.ppEnabledExtensionNames = iext.data();
    if (vkCreateInstance(&ici, nullptr, &m_inst) != VK_SUCCESS) return fail("Vulkan instance");

    // the app's own card
    auto uuid = [](PFN_vkGetPhysicalDeviceProperties2 props, VkPhysicalDevice pd) {
        VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
        props(pd, &p2);
        return QByteArray(reinterpret_cast<const char *>(id.deviceUUID), VK_UUID_SIZE);
    };
    QByteArray wanted;
    if (m_app) wanted = uuid(reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(m_app->instance()->getInstanceProcAddr("vkGetPhysicalDeviceProperties2")), m_app->physicalDevice());
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(m_inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(m_inst, &n, pds.data());
    for (VkPhysicalDevice pd : pds) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(pd, &p);
        if (p.apiVersion < VK_API_VERSION_1_3) continue;
        if (m_app ? uuid(vkGetPhysicalDeviceProperties2, pd) == wanted : p.vendorID == 0x10DE || qEnvironmentVariableIsSet("LF_ANY_GPU")) { m_pd = pd; break; }
    }
    if (!m_pd) return fail(QCoreApplication::translate("Anr", "The graphics card or its driver does not offer Vulkan 1.3."));

    // the extensions ANR would use here, and what the frames need to cross between the devices
    q.instance = m_inst, q.physicalDevice = m_pd, q.getInstanceProcAddr = reinterpret_cast<void *>(vkGetInstanceProcAddr);
    ex = {};
    if (m_api.requiredExtensions(&q, &ex) != 0) return fail("anrGetRequiredVulkanExtensions");
    vkEnumerateDeviceExtensionProperties(m_pd, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> have(n);
    vkEnumerateDeviceExtensionProperties(m_pd, nullptr, &n, have.data());
    std::vector<const char *> ext;
    auto on = [&](const char *name) { for (const char *e : ext) if (!std::strcmp(e, name)) return true; return false; };
    auto add = [&](const char *name) {
        for (const VkExtensionProperties &e : have) if (!std::strcmp(e.extensionName, name)) { if (!on(name)) ext.push_back(name); return true; }
        return false;
    };
    for (uint32_t i = 0; i < ex.deviceRequiredCount; i++)
        if (!add(ex.deviceRequired[i])) return fail(QCoreApplication::translate("Anr", "The driver lacks %1.").arg(QString::fromLatin1(ex.deviceRequired[i])));
    for (uint32_t i = 0; i < ex.deviceOptionalCount; i++) add(ex.deviceOptional[i]);
    add(VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME);

    // Every core feature the card has, but bounds checks on each buffer access, which only cost time; and the ones that
    // come with those extensions. By number: a system's Vulkan headers may be older than the extension.
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    VkPhysicalDeviceVulkan11Features f11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &f12};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f11};
    struct Features { VkStructureType type; void *next; VkBool32 on[8]; };
    static const struct { const char *ext; int type; } kinds[] = {
        {"VK_KHR_cooperative_matrix", 1000506000}, {"VK_NV_cooperative_matrix2", 1000593000}, {"VK_EXT_shader_float8", 1000567000},
        {"VK_NV_cuda_kernel_launch", 1000307003}};
    Features extra[std::size(kinds)] = {};
    void **tail = &f13.pNext;
    for (size_t i = 0; i < std::size(kinds); i++) {
        if (!on(kinds[i].ext)) continue;
        extra[i].type = VkStructureType(kinds[i].type);
        *tail = &extra[i], tail = &extra[i].next;
    }
    vkGetPhysicalDeviceFeatures2(m_pd, &f2);
    f2.features.robustBufferAccess = VK_FALSE, f13.robustImageAccess = VK_FALSE;
    extra[0].on[1] = VK_FALSE; // cooperativeMatrixRobustBufferAccess

    vkGetPhysicalDeviceQueueFamilyProperties(m_pd, &n, nullptr);
    std::vector<VkQueueFamilyProperties> qs(n);
    vkGetPhysicalDeviceQueueFamilyProperties(m_pd, &n, qs.data());
    const VkQueueFlags both = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;
    for (m_family = 0; m_family < n && (qs[m_family].queueFlags & both) != both;) m_family++;
    if (m_family == n) return fail("Vulkan queue");
    const float prio = 1;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = m_family, qci.queueCount = 1, qci.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
    dci.queueCreateInfoCount = 1, dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = uint32_t(ext.size()), dci.ppEnabledExtensionNames = ext.data();
    if (vkCreateDevice(m_pd, &dci, nullptr, &m_dev) != VK_SUCCESS) return fail("Vulkan device");
    vkGetDeviceQueue(m_dev, m_family, 0, &m_queue);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, pci.queueFamilyIndex = m_family;
    if (vkCreateCommandPool(m_dev, &pci, nullptr, &m_pool) != VK_SUCCESS) return fail("Vulkan command pool");
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = m_pool, cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, cai.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(m_dev, &cai, &m_cmd) != VK_SUCCESS) return fail("Vulkan command buffer");

    anr::InitDesc id;
    id.appName = "dlss5-liveflow", id.assetDir = m_dir.constData();
    if (qEnvironmentVariableIsSet("LF_ANR_LOG")) id.logLevel = 3;
    id.log = [](int, const char *m, void *) { std::fprintf(stderr, "anr: %s\n", m); };
    id.instance = m_inst, id.physicalDevice = m_pd, id.device = m_dev;
    id.getInstanceProcAddr = reinterpret_cast<void *>(vkGetInstanceProcAddr), id.getDeviceProcAddr = reinterpret_cast<void *>(vkGetDeviceProcAddr);
    id.instanceExtensions = iext.data(), id.instanceExtensionCount = uint32_t(iext.size());
    id.deviceExtensions = ext.data(), id.deviceExtensionCount = uint32_t(ext.size());
    if (const int r = m_api.init(&id, &m_ctx); r != 0 || !m_ctx) {
        const QString text = lastError();
        m_ctx = nullptr;
        return fail(text.isEmpty() ? QString::fromLatin1(m_api.resultString(r)) : text);
    }
    return true;
}

anr::Caps AnrDevice::caps(anr::Feature f) const {
    anr::Caps c;
    c.feature = f;
    if (m_api.capabilities(m_ctx, f, &c) != 0) c.supported = 0;
    return c;
}

QString AnrDevice::lastError() const { const char *e = m_api.lastError(m_ctx); return e ? QString::fromUtf8(e) : QString(); }

uint32_t AnrDevice::memoryType(uint32_t bits, VkMemoryPropertyFlags want) const {
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(m_pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return UINT32_MAX;
}

bool AnrDevice::createImage(Image &i, QSize size, VkFormat format) {
    destroy(i);
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.imageType = VK_IMAGE_TYPE_2D, ci.format = format, ci.extent = {uint32_t(size.width()), uint32_t(size.height()), 1};
    ci.mipLevels = 1, ci.arrayLayers = 1, ci.samples = VK_SAMPLE_COUNT_1_BIT, ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (vkCreateImage(m_dev, &ci, nullptr, &i.image) != VK_SUCCESS) return false;
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(m_dev, i.image, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size, ai.memoryTypeIndex = memoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (ai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(m_dev, &ai, nullptr, &i.mem) != VK_SUCCESS ||
        vkBindImageMemory(m_dev, i.image, i.mem, 0) != VK_SUCCESS) { destroy(i); return false; }
    i.format = format, i.size = size;
    return run([&](VkCommandBuffer cb) {
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = i.image, b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    });
}

void AnrDevice::destroy(Image &i) {
    if (i.image) vkDestroyImage(m_dev, i.image, nullptr);
    if (i.mem) vkFreeMemory(m_dev, i.mem, nullptr);
    i = Image{};
}

bool AnrDevice::createHostBuffer(Buffer &b, VkDeviceSize size) {
    destroy(b);
    VkBufferCreateInfo bc{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bc.size = size, bc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    if (vkCreateBuffer(m_dev, &bc, nullptr, &b.buffer) != VK_SUCCESS) return false;
    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(m_dev, b.buffer, &mr);
    const VkMemoryPropertyFlags base = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size, ai.memoryTypeIndex = memoryType(mr.memoryTypeBits, base | VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
    if (ai.memoryTypeIndex == UINT32_MAX) ai.memoryTypeIndex = memoryType(mr.memoryTypeBits, base);
    if (ai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(m_dev, &ai, nullptr, &b.mem) != VK_SUCCESS ||
        vkBindBufferMemory(m_dev, b.buffer, b.mem, 0) != VK_SUCCESS || vkMapMemory(m_dev, b.mem, 0, size, 0, &b.ptr) != VK_SUCCESS) { destroy(b); return false; }
    b.size = size;
    return true;
}

void AnrDevice::destroy(Buffer &b) {
    if (b.buffer) vkDestroyBuffer(m_dev, b.buffer, nullptr);
    if (b.mem) vkFreeMemory(m_dev, b.mem, nullptr);
    b = Buffer{};
}

bool AnrDevice::createShared(Shared &s, VkDeviceSize size) {
    destroy(s);
    SharedMemory m;
    if (!m_app || !m_app->createSharedBuffer(s.app, size, m)) return false;
    if (!importSharedBuffer(m_pd, m_dev, m, &s.own.buffer, &s.own.mem)) { destroy(s); return false; }
    s.own.size = size;
    return true;
}

void AnrDevice::destroy(Shared &s) {
    destroy(s.own);
    if (m_app) m_app->destroyHostBuffer(s.app);
}

bool AnrDevice::sharing() {
    if (m_sharing >= 0) return m_sharing;
    m_sharing = 0;
    if (!m_app) return false;
    const QSize size(256, 144);
    const VkDeviceSize bytes = VkDeviceSize(size.width()) * size.height() * 4;
    Shared in, out;
    QImage probe(size, QImage::Format_RGBA8888);
    for (int y = 0; y < probe.height(); y++) {
        auto *p = reinterpret_cast<quint32 *>(probe.scanLine(y));
        for (int x = 0; x < probe.width(); x++) p[x] = quint32(y * probe.width() + x) * 2654435761u;
    }
    VkTexture a, b;
    const VkBufferCopy all{0, 0, bytes};
    if (createShared(in, bytes) && createShared(out, bytes) && m_app->upload(probe, a) && m_app->createTexture(b, size, VK_FORMAT_R8G8B8A8_UNORM) &&
        m_app->runOnce([&](VkCommandBuffer cb) { m_app->recordToShared(cb, a, in.app); }) &&
        run([&](VkCommandBuffer cb) { fromApp(cb, in); vkCmdCopyBuffer(cb, in.own.buffer, out.own.buffer, 1, &all); toApp(cb, out); }) &&
        m_app->runOnce([&](VkCommandBuffer cb) { m_app->recordFromShared(cb, out.app, b); }))
        m_sharing = m_app->download(b) == probe;
    m_app->destroyTexture(a); m_app->destroyTexture(b);
    destroy(in); destroy(out);
    return m_sharing;
}

anr::Resource AnrDevice::resource(const Image &i) {
    anr::Resource r;
    r.kind = anr::kResourceImage, r.format = uint32_t(i.format), r.image = uint64_t(uintptr_t(i.image));
    r.w = uint32_t(i.size.width()), r.h = uint32_t(i.size.height()), r.layout = VK_IMAGE_LAYOUT_GENERAL;
    return r;
}

bool AnrDevice::run(const std::function<void(VkCommandBuffer)> &record) {
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(m_cmd, &bi) != VK_SUCCESS) return false;
    record(m_cmd);
    if (vkEndCommandBuffer(m_cmd) != VK_SUCCESS) return false;
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1, si.pCommandBuffers = &m_cmd;
    return vkQueueSubmit(m_queue, 1, &si, VK_NULL_HANDLE) == VK_SUCCESS && vkQueueWaitIdle(m_queue) == VK_SUCCESS;
}

void AnrDevice::clear(VkCommandBuffer cb, const Image &i, float value) {
    const VkClearColorValue c{{value, value, value, value}};
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdClearColorImage(cb, i.image, VK_IMAGE_LAYOUT_GENERAL, &c, 1, &all);
}

void AnrDevice::barrier(VkCommandBuffer cb) {
    VkMemoryBarrier b{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
    b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT, b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &b, 0, nullptr, 0, nullptr);
}

void AnrDevice::handOver(VkCommandBuffer cb, VkBuffer buf, uint32_t from, uint32_t to) {
    VkBufferMemoryBarrier m{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
    m.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT, m.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    m.srcQueueFamilyIndex = from, m.dstQueueFamilyIndex = to, m.buffer = buf, m.size = VK_WHOLE_SIZE;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 1, &m, 0, nullptr);
}
void AnrDevice::fromApp(VkCommandBuffer cb, const Shared &s) { handOver(cb, s.own.buffer, VK_QUEUE_FAMILY_EXTERNAL, m_family); }
void AnrDevice::toApp(VkCommandBuffer cb, const Shared &s) { handOver(cb, s.own.buffer, m_family, VK_QUEUE_FAMILY_EXTERNAL); }

static VkBufferImageCopy whole(const AnrDevice::Image &i, VkDeviceSize offset) {
    return {offset, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0, 0, 0}, {uint32_t(i.size.width()), uint32_t(i.size.height()), 1}};
}
void AnrDevice::copy(VkCommandBuffer cb, VkBuffer from, const Image &to, VkDeviceSize offset) {
    const VkBufferImageCopy r = whole(to, offset);
    vkCmdCopyBufferToImage(cb, from, to.image, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
}
void AnrDevice::copy(VkCommandBuffer cb, const Image &from, VkBuffer to) {
    const VkBufferImageCopy r = whole(from, 0);
    vkCmdCopyImageToBuffer(cb, from.image, VK_IMAGE_LAYOUT_GENERAL, to, 1, &r);
}
