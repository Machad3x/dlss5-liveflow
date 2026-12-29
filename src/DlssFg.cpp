#ifdef LF_HAVE_DLSS_FG
#include <vulkan/vulkan.h> // before Qt: its Vulkan headers turn the prototypes off
#include "DlssFg.h"
#include "NgxDll.h"
#include "SharedMemory.h"
#include "VkCompute.h"
#include "nvsdk_ngx_vk.h"
#include "nvsdk_ngx_helpers_vk.h"
#include "nvsdk_ngx_helpers_dlssg_vk.h"
#include <QCoreApplication>
#include <QDir>
#include <cstring>
#include <string>
#include <vector>

// Our NGX project id (any UUID; NGX keys its per-application data with it).
static const char *kProjectId = "2642c45a-e8c4-496a-9217-d7ce18cef74c";

namespace {
struct Image {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    NVSDK_NGX_Resource_VK res{};
};
} // namespace

struct DlssFg::Impl {
    std::wstring dir;
    NVSDK_NGX_FeatureCommonInfo info{};
    const wchar_t *paths[1] = {};
    VkInstance inst = VK_NULL_HANDLE;
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    VkDevice dev = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t qf = 0;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    bool ngx = false;
    unsigned multiMax = 1; // NGX's MultiFrameCountMax: generated frames per real frame
    NVSDK_NGX_Parameter *params = nullptr;
    NVSDK_NGX_Handle *feature = nullptr;
    QSize size;
    Image back, depth, mv, out;
    VkBuffer buf = VK_NULL_HANDLE;
    VkDeviceMemory bufMem = VK_NULL_HANDLE;
    void *map = nullptr;
    VkCompute *app = nullptr;
    bool share = false; // frames come and go in the two buffers below, the app device's and this one's view of each
    VkHostBuffer appIn, appOut;
    VkBuffer in = VK_NULL_HANDLE, outBuf = VK_NULL_HANDLE;
    VkDeviceMemory inMem = VK_NULL_HANDLE, outMem = VK_NULL_HANDLE;
    quint64 frameId = 0;
    bool primed = false; // NGX has seen a frame since the last reset

    uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) const {
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
            if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
        return UINT32_MAX;
    }
    bool makeImage(VkFormat fmt, bool rw, Image &o) {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D, ci.format = fmt, ci.extent = {uint32_t(size.width()), uint32_t(size.height()), 1};
        ci.mipLevels = 1, ci.arrayLayers = 1, ci.samples = VK_SAMPLE_COUNT_1_BIT, ci.tiling = VK_IMAGE_TILING_OPTIMAL;
        ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        if (vkCreateImage(dev, &ci, nullptr, &o.image) != VK_SUCCESS) return false;
        VkMemoryRequirements mr;
        vkGetImageMemoryRequirements(dev, o.image, &mr);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = mr.size, ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (ai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(dev, &ai, nullptr, &o.mem) != VK_SUCCESS) return false;
        vkBindImageMemory(dev, o.image, o.mem, 0);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = o.image, vi.viewType = VK_IMAGE_VIEW_TYPE_2D, vi.format = fmt, vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        if (vkCreateImageView(dev, &vi, nullptr, &o.view) != VK_SUCCESS) return false;
        o.res = NVSDK_NGX_Create_ImageView_Resource_VK(o.view, o.image, vi.subresourceRange, fmt, size.width(), size.height(), rw);
        return true;
    }
    void freeImage(Image &o) {
        if (o.view) vkDestroyImageView(dev, o.view, nullptr);
        if (o.image) vkDestroyImage(dev, o.image, nullptr);
        if (o.mem) vkFreeMemory(dev, o.mem, nullptr);
        o = Image{};
    }
    void freeSized() {
        if (!dev) return;
        vkDeviceWaitIdle(dev);
        if (feature) { NVSDK_NGX_VULKAN_ReleaseFeature(feature); feature = nullptr; }
        for (Image *i : {&back, &depth, &mv, &out}) freeImage(*i);
        if (buf) vkDestroyBuffer(dev, buf, nullptr), buf = VK_NULL_HANDLE;
        if (bufMem) vkFreeMemory(dev, bufMem, nullptr), bufMem = VK_NULL_HANDLE, map = nullptr;
        for (VkBuffer *b : {&in, &outBuf}) if (*b) vkDestroyBuffer(dev, *b, nullptr), *b = VK_NULL_HANDLE;
        for (VkDeviceMemory *m : {&inMem, &outMem}) if (*m) vkFreeMemory(dev, *m, nullptr), *m = VK_NULL_HANDLE;
        if (app) for (VkHostBuffer *b : {&appIn, &appOut}) app->destroyHostBuffer(*b);
        size = {};
        primed = false;
    }
    void begin() {
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(cmd, &bi);
    }
    bool submit() {
        vkEndCommandBuffer(cmd);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1, si.pCommandBuffers = &cmd;
        return vkQueueSubmit(queue, 1, &si, VK_NULL_HANDLE) == VK_SUCCESS && vkQueueWaitIdle(queue) == VK_SUCCESS;
    }
    void toGeneral(Image &im, VkImageLayout from) {
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.oldLayout = from, b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = im.image, b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT, b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    }
    void handOver(VkBuffer b, uint32_t from, uint32_t to) { // a shared buffer, from or to the app's device
        VkBufferMemoryBarrier m{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        m.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT, m.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        m.srcQueueFamilyIndex = from, m.dstQueueFamilyIndex = to, m.buffer = b, m.size = VK_WHOLE_SIZE;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 1, &m, 0, nullptr);
    }
    // The two shared buffers, and a picture there and back: a driver that shares memory wrongly must not reach the screen.
    bool shareBuffers(VkDeviceSize bytes) {
        SharedMemory a, b;
        const bool made = app->createSharedBuffer(appIn, bytes, a) && app->createSharedBuffer(appOut, bytes, b);
        const bool gotIn = importSharedBuffer(pd, dev, a, &in, &inMem), gotOut = importSharedBuffer(pd, dev, b, &outBuf, &outMem);
        if (!made || !gotIn || !gotOut) return false;
        QImage probe(size, QImage::Format_RGBA8888);
        for (int y = 0; y < probe.height(); y++) {
            auto *p = reinterpret_cast<quint32 *>(probe.scanLine(y));
            for (int x = 0; x < probe.width(); x++) p[x] = quint32(y * probe.width() + x) * 2654435761u;
        }
        const GpuFrame f = app->frame(size);
        if (!f || !app->upload(probe, *f) || !app->runOnce([&](VkCommandBuffer cb) { app->recordToShared(cb, *f, appIn); })) return false;
        const VkBufferCopy all{0, 0, bytes};
        begin();
        handOver(in, VK_QUEUE_FAMILY_EXTERNAL, qf);
        vkCmdCopyBuffer(cmd, in, outBuf, 1, &all);
        handOver(outBuf, qf, VK_QUEUE_FAMILY_EXTERNAL);
        if (!submit()) return false;
        const GpuFrame back = app->frame(size);
        if (!back || !app->runOnce([&](VkCommandBuffer cb) { app->recordFromShared(cb, appOut, *back); })) return false;
        return app->download(*back) == probe;
    }
    bool evaluate(int i, int count, bool first, VkBuffer from, VkBuffer to);
    // The feature and its images at this size (NGX's feature is created for one output size).
    bool resize(QSize s) {
        freeSized();
        size = s;
        const VkDeviceSize bytes = VkDeviceSize(s.width()) * s.height() * 4;
        VkBufferCreateInfo bc{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bc.size = bytes, bc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        if (vkCreateBuffer(dev, &bc, nullptr, &buf) != VK_SUCCESS) return false;
        VkMemoryRequirements mr;
        vkGetBufferMemoryRequirements(dev, buf, &mr);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = mr.size;
        ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        if (ai.memoryTypeIndex == UINT32_MAX) ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if (ai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(dev, &ai, nullptr, &bufMem) != VK_SUCCESS) return false;
        vkBindBufferMemory(dev, buf, bufMem, 0);
        if (vkMapMemory(dev, bufMem, 0, bytes, 0, &map) != VK_SUCCESS) return false;
        if (!makeImage(VK_FORMAT_R8G8B8A8_UNORM, false, back) || !makeImage(VK_FORMAT_R32_SFLOAT, false, depth) ||
            !makeImage(VK_FORMAT_R16G16_SFLOAT, false, mv) || !makeImage(VK_FORMAT_R8G8B8A8_UNORM, true, out))
            return false;
        // no game data: zero motion and a flat depth, set once
        begin();
        for (Image *im : {&back, &depth, &mv, &out}) toGeneral(*im, VK_IMAGE_LAYOUT_UNDEFINED);
        const VkImageSubresourceRange rng{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkClearColorValue zero{{0, 0, 0, 0}}, one{{1, 0, 0, 0}};
        vkCmdClearColorImage(cmd, mv.image, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &rng);
        vkCmdClearColorImage(cmd, depth.image, VK_IMAGE_LAYOUT_GENERAL, &one, 1, &rng);
        if (!submit()) return false;
        NVSDK_NGX_DLSSG_Create_Params cp{};
        cp.Width = s.width(), cp.Height = s.height(), cp.RenderWidth = s.width(), cp.RenderHeight = s.height();
        cp.NativeBackbufferFormat = VK_FORMAT_R8G8B8A8_UNORM;
        NVSDK_NGX_Parameter_SetUI(params, NVSDK_NGX_DLSSG_Parameter_Width, s.width());
        NVSDK_NGX_Parameter_SetUI(params, NVSDK_NGX_DLSSG_Parameter_Height, s.height());
        NVSDK_NGX_Parameter_SetUI(params, NVSDK_NGX_DLSSG_Parameter_InternalWidth, s.width());
        NVSDK_NGX_Parameter_SetUI(params, NVSDK_NGX_DLSSG_Parameter_InternalHeight, s.height());
        NVSDK_NGX_Parameter_SetUI(params, NVSDK_NGX_DLSSG_Parameter_DynamicResolution, 0u);
        begin();
        const NVSDK_NGX_Result r = NGX_VK_CREATE_DLSSG(cmd, 1, 1, &feature, params, &cp);
        if (!submit() || NVSDK_NGX_FAILED(r) || !feature) return false;
        share = share && shareBuffers(bytes);
        return true;
    }
};

DlssFg::DlssFg() : d(std::make_unique<Impl>()) {}

DlssFg::~DlssFg() {
    if (!d->dev) { if (d->inst) vkDestroyInstance(d->inst, nullptr); return; }
    d->freeSized();
    if (d->params) NVSDK_NGX_VULKAN_DestroyParameters(d->params);
    if (d->ngx) NVSDK_NGX_VULKAN_Shutdown1(d->dev);
    if (d->pool) vkDestroyCommandPool(d->dev, d->pool, nullptr);
    vkDestroyDevice(d->dev, nullptr);
    if (d->inst) vkDestroyInstance(d->inst, nullptr);
}

int DlssFg::maxMultiplier() const { return int(d->multiMax) + 1; }

bool DlssFg::init(const QString &runtimeDir, QString *why, VkCompute *shared) {
    auto fail = [why](const QString &m) { if (why) *why = m; return false; };
    if (!fgLibValid(runtimeDir)) // missing, cut short or not NVIDIA's file: it never gets loaded
        return fail(QCoreApplication::translate("DlssFg", "DLSS Frame Generation is not downloaded."));
    // on NVK, every card but RTX 40 needs NGX's kernels built outside the driver (DlssgOpen.cpp)
    if (const int nvk = qEnvironmentVariableIntValue("DLSSG_OPEN_NVK_ARCH"); nvk && nvk != 8 && qEnvironmentVariableIsEmpty("DLSSG_OPEN_PTXAS"))
        return fail(QCoreApplication::translate("DlssFg", "On Mesa's NVK it needs NVIDIA's ptxas, from the cuda package."));
    d->dir = QDir::toNativeSeparators(runtimeDir).toStdWString();
    d->paths[0] = d->dir.c_str();
    d->info.PathListInfo.Path = d->paths, d->info.PathListInfo.Length = 1;
    d->info.LoggingInfo.MinimumLoggingLevel = NVSDK_NGX_LOGGING_LEVEL_OFF;
    NVSDK_NGX_FeatureDiscoveryInfo disc{};
    disc.SDKVersion = NVSDK_NGX_Version_API;
    disc.FeatureID = NVSDK_NGX_Feature_FrameGeneration;
    disc.Identifier.IdentifierType = NVSDK_NGX_Application_Identifier_Type_Project_Id;
    disc.Identifier.v.ProjectDesc.ProjectId = kProjectId;
    disc.Identifier.v.ProjectDesc.EngineType = NVSDK_NGX_ENGINE_TYPE_CUSTOM;
    disc.Identifier.v.ProjectDesc.EngineVersion = "1.0";
    disc.ApplicationDataPath = d->dir.c_str();
    disc.FeatureInfo = &d->info;

    std::vector<const char *> iext;
    { uint32_t n = 0; VkExtensionProperties *p = nullptr;
      if (NVSDK_NGX_SUCCEED(NVSDK_NGX_VULKAN_GetFeatureInstanceExtensionRequirements(&disc, &n, &p)))
          for (uint32_t i = 0; i < n && p; i++) iext.push_back(p[i].extensionName); }
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "dlss5-liveflow DLSS FG", app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app, ici.enabledExtensionCount = uint32_t(iext.size()), ici.ppEnabledExtensionNames = iext.data();
    if (vkCreateInstance(&ici, nullptr, &d->inst) != VK_SUCCESS) return fail("Vulkan instance");
    uint32_t npd = 0;
    vkEnumeratePhysicalDevices(d->inst, &npd, nullptr);
    std::vector<VkPhysicalDevice> pds(npd);
    vkEnumeratePhysicalDevices(d->inst, &npd, pds.data());
    for (VkPhysicalDevice p : pds) {
        VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(p, &pp);
        if (pp.vendorID == 0x10de) { d->pd = p; break; }
    }
    if (!d->pd) return fail(QCoreApplication::translate("DlssFg", "DLSS Frame Generation needs an NVIDIA GPU."));

    uint32_t nall = 0;
    vkEnumerateDeviceExtensionProperties(d->pd, nullptr, &nall, nullptr);
    std::vector<VkExtensionProperties> all(nall);
    vkEnumerateDeviceExtensionProperties(d->pd, nullptr, &nall, all.data());
    auto has = [&](const char *n) { for (auto &e : all) if (!strcmp(e.extensionName, n)) return true; return false; };
    std::vector<std::string> want = {"VK_NVX_binary_import", "VK_NVX_image_view_handle", "VK_KHR_push_descriptor", "VK_KHR_external_memory_fd"};
    { uint32_t n = 0; VkExtensionProperties *p = nullptr;
      if (NVSDK_NGX_SUCCEED(NVSDK_NGX_VULKAN_GetFeatureDeviceExtensionRequirements(d->inst, d->pd, &disc, &n, &p)))
          for (uint32_t i = 0; i < n && p; i++) want.push_back(p[i].extensionName); }
    std::vector<const char *> dext;
    for (auto &w : want) {
        bool dup = false;
        for (const char *e : dext) dup |= w == e;
        if (!dup && has(w.c_str())) dext.push_back(w.c_str());
    }
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    VkPhysicalDeviceVulkan11Features f11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &f12};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f11};
    vkGetPhysicalDeviceFeatures2(d->pd, &f2);
    uint32_t nq = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(d->pd, &nq, nullptr);
    std::vector<VkQueueFamilyProperties> qs(nq);
    vkGetPhysicalDeviceQueueFamilyProperties(d->pd, &nq, qs.data());
    for (uint32_t i = 0; i < nq; i++)
        if ((qs[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) == (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)) { d->qf = i; break; }
    const float prio = 1;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = d->qf, qci.queueCount = 1, qci.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
    dci.queueCreateInfoCount = 1, dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = uint32_t(dext.size()), dci.ppEnabledExtensionNames = dext.data();
    if (vkCreateDevice(d->pd, &dci, nullptr, &d->dev) != VK_SUCCESS) return fail("Vulkan device");
    vkGetDeviceQueue(d->dev, d->qf, 0, &d->queue);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, pci.queueFamilyIndex = d->qf;
    if (vkCreateCommandPool(d->dev, &pci, nullptr, &d->pool) != VK_SUCCESS) return fail("Vulkan command pool");
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = d->pool, cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, cai.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(d->dev, &cai, &d->cmd) != VK_SUCCESS) return fail("Vulkan command buffer");

    NVSDK_NGX_Result r = NVSDK_NGX_VULKAN_Init_with_ProjectID(kProjectId, NVSDK_NGX_ENGINE_TYPE_CUSTOM, "1.0", d->dir.c_str(), d->inst, d->pd, d->dev,
                                                              vkGetInstanceProcAddr, vkGetDeviceProcAddr, &d->info, NVSDK_NGX_Version_API);
    if (NVSDK_NGX_FAILED(r)) return fail(QString("NGX init 0x%1").arg(uint(r), 0, 16));
    d->ngx = true;
    NVSDK_NGX_Parameter *caps = nullptr;
    int available = 0;
    if (NVSDK_NGX_SUCCEED(NVSDK_NGX_VULKAN_GetCapabilityParameters(&caps)) && caps) {
        NVSDK_NGX_Parameter_GetI(caps, NVSDK_NGX_Parameter_FrameGeneration_Available, &available);
        NVSDK_NGX_Parameter_GetUI(caps, NVSDK_NGX_DLSSG_Parameter_MultiFrameCountMax, &d->multiMax);
        NVSDK_NGX_VULKAN_DestroyParameters(caps);
    }
    if (!available)
        return fail(QCoreApplication::translate("DlssFg", "This GPU or driver does not offer DLSS Frame Generation (on RTX 20/30 it needs dlssg-open, built with the app)."));
    d->multiMax = qMax(1u, d->multiMax);
    if (NVSDK_NGX_FAILED(NVSDK_NGX_VULKAN_AllocateParameters(&d->params)) || !d->params) return fail("NGX parameters");
    d->app = shared;
    d->share = shared != nullptr; // resize() finds out whether it works
    return true;
}

// Generated frame i of count into `to`; `from` is the new back buffer, given with the first one. Both are cur-sized RGBA8.
bool DlssFg::Impl::evaluate(int i, int count, bool first, VkBuffer from, VkBuffer to) {
    const uint32_t w = uint32_t(size.width()), h = uint32_t(size.height());
    VkBufferImageCopy reg{};
    reg.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    reg.imageExtent = {w, h, 1};
    static const float ident[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
    begin();
    if (from) {
        if (from == in) handOver(from, VK_QUEUE_FAMILY_EXTERNAL, qf);
        vkCmdCopyBufferToImage(cmd, from, back.image, VK_IMAGE_LAYOUT_GENERAL, 1, &reg);
    }
    toGeneral(back, VK_IMAGE_LAYOUT_GENERAL);
    NVSDK_NGX_VK_DLSSG_Eval_Params ep{};
    ep.pBackbuffer = &back.res, ep.pDepth = &depth.res, ep.pMVecs = &mv.res, ep.pOutputInterpFrame = &out.res;
    NVSDK_NGX_DLSSG_Opt_Eval_Params o{};
    o.multiFrameCount = unsigned(count), o.multiFrameIndex = unsigned(i);
    memcpy(o.cameraViewToClip, ident, sizeof ident), memcpy(o.clipToCameraView, ident, sizeof ident);
    memcpy(o.clipToLensClip, ident, sizeof ident), memcpy(o.clipToPrevClip, ident, sizeof ident), memcpy(o.prevClipToClip, ident, sizeof ident);
    o.mvecScale[0] = 1.0f / w, o.mvecScale[1] = 1.0f / h;
    o.cameraUp[1] = 1, o.cameraRight[0] = 1, o.cameraFwd[2] = 1;
    o.cameraNear = 0.1f, o.cameraFar = 1000.0f, o.cameraFOV = 1.0f, o.cameraAspectRatio = float(w) / h;
    o.cameraMotionIncluded = true;
    o.reset = first;
    o.mvecsSubrectSize = {w, h};
    o.depthSubrectSize = o.backbufferSubrectSize = o.outputInterpSubrectSize = o.mvecsSubrectSize;
    NVSDK_NGX_Parameter_SetULL(params, NVSDK_NGX_DLSSG_Parameter_BackbufferFrameID, frameId);
    const NVSDK_NGX_Result r = NGX_VK_EVALUATE_DLSSG(cmd, feature, params, &ep, &o);
    toGeneral(out, VK_IMAGE_LAYOUT_GENERAL);
    vkCmdCopyImageToBuffer(cmd, out.image, VK_IMAGE_LAYOUT_GENERAL, to, 1, &reg);
    if (to == outBuf) handOver(to, qf, VK_QUEUE_FAMILY_EXTERNAL);
    return submit() && NVSDK_NGX_SUCCEED(r);
}

QList<QImage> DlssFg::generate(const QImage &real, int count, double, bool reset) {
    if (!d->params) return {};
    if (count < 1) { d->primed = false; return {}; } // this frame is skipped: the next one starts the history over
    const QImage cur = real.format() == QImage::Format_RGBA8888 ? real : real.convertToFormat(QImage::Format_RGBA8888);
    if (cur.size() != d->size && !d->resize(cur.size())) { d->freeSized(); return {}; }
    count = qMin(count, int(d->multiMax));
    const bool first = reset || !d->primed;
    ++d->frameId;
    // the buffer carries the back buffer in and each generated frame out
    for (int y = 0; y < cur.height(); y++)
        memcpy(static_cast<uchar *>(d->map) + qsizetype(y) * cur.width() * 4, cur.constScanLine(y), size_t(cur.width()) * 4);
    QList<QImage> frames;
    for (int i = 1; i <= (first ? 1 : count); i++) { // first: NGX only takes the frame in
        if (!d->evaluate(i, count, first, i == 1 ? d->buf : VK_NULL_HANDLE, d->buf)) { d->freeSized(); return {}; }
        if (first) continue;
        QImage f(cur.size(), QImage::Format_RGBA8888);
        for (int y = 0; y < cur.height(); y++)
            memcpy(f.scanLine(y), static_cast<const uchar *>(d->map) + qsizetype(y) * cur.width() * 4, size_t(cur.width()) * 4);
        frames << f;
    }
    d->primed = true;
    return frames;
}

bool DlssFg::onGpu() const { return d->share; }

QList<GpuFrame> DlssFg::generateOnGpu(const GpuFrame &real, int count, double, bool reset) {
    if (!d->params || !real) return {};
    if (count < 1) { d->primed = false; return {}; }
    if (real->size != d->size && !d->resize(real->size)) { d->freeSized(); return {}; }
    if (!d->share) return {}; // found out just now: from the next frame on, through the host
    count = qMin(count, int(d->multiMax));
    const bool first = reset || !d->primed;
    ++d->frameId;
    if (!d->app->runOnce([&](VkCommandBuffer cb) { d->app->recordToShared(cb, *real, d->appIn); })) return {};
    QList<GpuFrame> frames;
    for (int i = 1; i <= (first ? 1 : count); i++) {
        if (!d->evaluate(i, count, first, i == 1 ? d->in : VK_NULL_HANDLE, d->outBuf)) { d->freeSized(); return {}; }
        if (first) continue;
        const GpuFrame f = d->app->frame(real->size);
        if (!f || !d->app->runOnce([&](VkCommandBuffer cb) { d->app->recordFromShared(cb, d->appOut, *f); })) return {};
        frames << f;
    }
    d->primed = true;
    return frames;
}

#else // built without NVIDIA's NGX SDK (-DLF_DLSS_FG=OFF or no network at configure time)
#include "DlssFg.h"
#include <QCoreApplication>
struct DlssFg::Impl {};
DlssFg::DlssFg() : d(std::make_unique<Impl>()) {}
DlssFg::~DlssFg() = default;
bool DlssFg::init(const QString &, QString *why, VkCompute *) {
    if (why) *why = QCoreApplication::translate("DlssFg", "This build has no DLSS Frame Generation.");
    return false;
}
QList<QImage> DlssFg::generate(const QImage &, int, double, bool) { return {}; }
bool DlssFg::onGpu() const { return false; }
QList<GpuFrame> DlssFg::generateOnGpu(const GpuFrame &, int, double, bool) { return {}; }
int DlssFg::maxMultiplier() const { return 1; }
#endif
