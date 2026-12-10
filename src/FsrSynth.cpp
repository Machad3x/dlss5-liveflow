#include <vulkan/vulkan.h> // before Qt: its Vulkan headers turn the prototypes off
#include "FsrSynth.h"
#include <FidelityFX/host/backends/vk/ffx_vk.h>
#include <FidelityFX/host/ffx_frameinterpolation.h>
#include <FidelityFX/host/ffx_opticalflow.h>
#include <QCoreApplication>
#include <cstring>
#include <vector>

namespace {
struct Img {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory mem = VK_NULL_HANDLE;
    VkImageCreateInfo ci{};
};
} // namespace

struct FsrSynth::Impl {
    VkInstance inst = VK_NULL_HANDLE;
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    VkDevice dev = VK_NULL_HANDLE;
    VkQueue q = VK_NULL_HANDLE;
    uint32_t qf = 0;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkDeviceContext dc{}; // the backend keeps a pointer to it

    // per size
    int W = 0, H = 0;
    VkBuffer buf = VK_NULL_HANDLE;
    VkDeviceMemory bufMem = VK_NULL_HANDLE;
    void *map = nullptr;
    Img back, depth, mv, out;
    std::vector<char> scratch;
    FfxInterface ffx{};
    bool ofMade = false, fiMade = false;
    FfxOpticalflowContext of{};
    FfxFrameInterpolationContext fi{};
    uint32_t sharedId = 0;
    bool sharedMade = false;
    FfxResourceInternal ofVec{}, ofScd{}, dilD{}, dilMv{}, recD{};
    std::vector<FfxResourceInternal> made; // shared resources to destroy
    uint64_t frameId = 0;

    bool create(const FfxCreateResourceDescription &desc, FfxResourceInternal &r) {
        if (ffx.fpCreateResource(&ffx, &desc, sharedId, &r) != FFX_OK) return false;
        made.push_back(r);
        return true;
    }

    uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) const {
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
            if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
        return UINT32_MAX;
    }
    bool makeImage(Img &im, VkFormat f) {
        im.ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        im.ci.imageType = VK_IMAGE_TYPE_2D, im.ci.format = f, im.ci.extent = {uint32_t(W), uint32_t(H), 1};
        im.ci.mipLevels = 1, im.ci.arrayLayers = 1, im.ci.samples = VK_SAMPLE_COUNT_1_BIT, im.ci.tiling = VK_IMAGE_TILING_OPTIMAL;
        im.ci.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        if (vkCreateImage(dev, &im.ci, nullptr, &im.image) != VK_SUCCESS) return false;
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(dev, im.image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size, ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        return vkAllocateMemory(dev, &ai, nullptr, &im.mem) == VK_SUCCESS && vkBindImageMemory(dev, im.image, im.mem, 0) == VK_SUCCESS;
    }
    void freeImage(Img &im) {
        if (im.image) vkDestroyImage(dev, im.image, nullptr);
        if (im.mem) vkFreeMemory(dev, im.mem, nullptr);
        im = {};
    }
    void barrier(VkImage img, VkImageLayout from, VkImageLayout to) {
        VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
        b.srcAccessMask = b.dstAccessMask = VK_ACCESS_MEMORY_WRITE_BIT | VK_ACCESS_MEMORY_READ_BIT;
        b.oldLayout = from, b.newLayout = to, b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = img, b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
    }
    void begin() {
        vkResetCommandBuffer(cmd, 0);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cmd, &bi);
    }
    bool submit() {
        if (vkEndCommandBuffer(cmd) != VK_SUCCESS) return false;
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1, si.pCommandBuffers = &cmd;
        vkResetFences(dev, 1, &fence);
        return vkQueueSubmit(q, 1, &si, fence) == VK_SUCCESS && vkWaitForFences(dev, 1, &fence, VK_TRUE, UINT64_MAX) == VK_SUCCESS;
    }
    FfxResource res(Img &im, const wchar_t *name, FfxResourceStates st, bool uav) {
        return ffxGetResourceVK((void *)im.image, ffxGetImageResourceDescriptionVK(im.image, im.ci, uav ? FFX_RESOURCE_USAGE_UAV : FFX_RESOURCE_USAGE_READ_ONLY), name, st);
    }
    void copyIn(Img &im, VkImageLayout back) {
        VkBufferImageCopy reg{};
        reg.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, reg.imageExtent = {uint32_t(W), uint32_t(H), 1};
        barrier(im.image, back, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(cmd, buf, im.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &reg);
        barrier(im.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, back);
    }

    void releaseSize() {
        if (!dev) return;
        vkDeviceWaitIdle(dev);
        if (fiMade) ffxFrameInterpolationContextDestroy(&fi);
        if (ofMade) ffxOpticalflowContextDestroy(&of);
        if (sharedMade) {
            for (FfxResourceInternal r : made) ffx.fpDestroyResource(&ffx, r, sharedId);
            made.clear();
            ffx.fpDestroyBackendContext(&ffx, sharedId);
        }
        fiMade = ofMade = sharedMade = false;
        ofVec = ofScd = dilD = dilMv = recD = {};
        for (Img *im : {&back, &depth, &mv, &out}) freeImage(*im);
        if (buf) vkDestroyBuffer(dev, buf, nullptr);
        if (bufMem) vkFreeMemory(dev, bufMem, nullptr);
        buf = VK_NULL_HANDLE, bufMem = VK_NULL_HANDLE, map = nullptr, W = H = 0;
    }

    bool resize(int w, int h) {
        releaseSize();
        W = w, H = h;
        const VkDeviceSize bytes = VkDeviceSize(W) * H * 4;
        VkBufferCreateInfo bc{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bc.size = bytes, bc.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        if (vkCreateBuffer(dev, &bc, nullptr, &buf) != VK_SUCCESS) return false;
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(dev, buf, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        if (ai.memoryTypeIndex == UINT32_MAX) ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if (vkAllocateMemory(dev, &ai, nullptr, &bufMem) != VK_SUCCESS || vkBindBufferMemory(dev, buf, bufMem, 0) != VK_SUCCESS ||
            vkMapMemory(dev, bufMem, 0, bytes, 0, &map) != VK_SUCCESS) return false;
        if (!makeImage(back, VK_FORMAT_R8G8B8A8_UNORM) || !makeImage(depth, VK_FORMAT_R32_SFLOAT) ||
            !makeImage(mv, VK_FORMAT_R16G16_SFLOAT) || !makeImage(out, VK_FORMAT_R8G8B8A8_UNORM)) return false;
        begin();
        VkClearColorValue zero{}, one{};
        one.float32[0] = 1;
        const VkImageSubresourceRange rng{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        for (Img *im : {&back, &depth, &mv, &out}) barrier(im->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdClearColorImage(cmd, mv.image, VK_IMAGE_LAYOUT_GENERAL, &zero, 1, &rng);
        vkCmdClearColorImage(cmd, depth.image, VK_IMAGE_LAYOUT_GENERAL, &one, 1, &rng); // flat, far
        for (Img *im : {&back, &depth, &mv}) barrier(im->image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        if (!submit()) return false;

        if (scratch.empty()) {
            dc = {dev, pd, vkGetDeviceProcAddr};
            const size_t sz = ffxGetScratchMemorySizeVK(pd, 4);
            scratch.assign(sz, 0);
            if (ffxGetInterfaceVK(&ffx, ffxGetDeviceVK(&dc), scratch.data(), sz, 4) != FFX_OK) return false;
        }
        if (ffx.fpCreateBackendContext(&ffx, FFX_EFFECT_SHAREDRESOURCES, nullptr, &sharedId) != FFX_OK) return false;
        sharedMade = true;
        FfxOpticalflowContextDescription od{};
        od.backendInterface = ffx, od.resolution = {uint32_t(W), uint32_t(H)};
        if (ffxOpticalflowContextCreate(&of, &od) != FFX_OK) return false;
        ofMade = true;
        FfxFrameInterpolationContextDescription fd{};
        fd.backendInterface = ffx, fd.maxRenderSize = {uint32_t(W), uint32_t(H)}, fd.displaySize = fd.maxRenderSize;
        fd.backBufferFormat = FFX_SURFACE_FORMAT_R8G8B8A8_UNORM, fd.previousInterpolationSourceFormat = fd.backBufferFormat;
        fd.flags = FFX_FRAMEINTERPOLATION_ENABLE_DISPLAY_RESOLUTION_MOTION_VECTORS;
        if (ffxFrameInterpolationContextCreate(&fi, &fd) != FFX_OK) return false;
        fiMade = true;
        FfxOpticalflowSharedResourceDescriptions ofr{};
        FfxFrameInterpolationSharedResourceDescriptions fir{};
        return ffxOpticalflowGetSharedResourceDescriptions(&of, &ofr) == FFX_OK &&
               create(ofr.opticalFlowVector, ofVec) && create(ofr.opticalFlowSCD, ofScd) &&
               ffxFrameInterpolationGetSharedResourceDescriptions(&fi, &fir) == FFX_OK &&
               create(fir.dilatedDepth, dilD) && create(fir.dilatedMotionVectors, dilMv) &&
               create(fir.reconstructedPrevNearestDepth, recD);
    }
};

FsrSynth::FsrSynth() : d(std::make_unique<Impl>()) {}

FsrSynth::~FsrSynth() {
    d->releaseSize();
    if (d->dev) {
        if (d->fence) vkDestroyFence(d->dev, d->fence, nullptr);
        if (d->pool) vkDestroyCommandPool(d->dev, d->pool, nullptr);
        vkDestroyDevice(d->dev, nullptr);
    }
    if (d->inst) vkDestroyInstance(d->inst, nullptr);
}

bool FsrSynth::init(QString *why) {
    auto fail = [why](const QString &m) { if (why) *why = m; return false; };
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "dlss5-liveflow FSR FG", app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ic.pApplicationInfo = &app;
    if (vkCreateInstance(&ic, nullptr, &d->inst) != VK_SUCCESS) return fail(QCoreApplication::translate("FsrFg", "Vulkan is not available."));
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(d->inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(d->inst, &n, pds.data());
    for (VkPhysicalDevice p : pds) { // the same card as the rest of the app: the NVIDIA one
        VkPhysicalDeviceProperties pr;
        vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.vendorID == 0x10de && pr.apiVersion >= VK_API_VERSION_1_3) { d->pd = p; break; }
    }
    if (!d->pd) return fail(QCoreApplication::translate("FsrFg", "No NVIDIA GPU with Vulkan 1.3 was found."));
    vkGetPhysicalDeviceQueueFamilyProperties(d->pd, &n, nullptr);
    std::vector<VkQueueFamilyProperties> qfs(n);
    vkGetPhysicalDeviceQueueFamilyProperties(d->pd, &n, qfs.data());
    for (uint32_t i = 0; i < n; i++)
        if (qfs[i].queueFlags & VK_QUEUE_COMPUTE_BIT && qfs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) { d->qf = i; break; }
    // the backend picks code paths from what the device supports, so turn on everything it has
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceVulkan11Features f11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &f11, f11.pNext = &f12, f12.pNext = &f13;
    vkGetPhysicalDeviceFeatures2(d->pd, &f2);
    f13.robustImageAccess = VK_FALSE;
    const char *exts[] = {VK_EXT_SUBGROUP_SIZE_CONTROL_EXTENSION_NAME, VK_KHR_SHADER_FLOAT16_INT8_EXTENSION_NAME,
                          VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME, VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME,
                          VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME, VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME};
    const float pri = 1;
    VkDeviceQueueCreateInfo qc{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qc.queueFamilyIndex = d->qf, qc.queueCount = 1, qc.pQueuePriorities = &pri;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.pNext = &f2, dci.queueCreateInfoCount = 1, dci.pQueueCreateInfos = &qc;
    dci.enabledExtensionCount = uint32_t(std::size(exts)), dci.ppEnabledExtensionNames = exts;
    if (vkCreateDevice(d->pd, &dci, nullptr, &d->dev) != VK_SUCCESS) return fail(QCoreApplication::translate("FsrFg", "The GPU could not be opened for FSR."));
    vkGetDeviceQueue(d->dev, d->qf, 0, &d->q);
    VkCommandPoolCreateInfo pc{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pc.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, pc.queueFamilyIndex = d->qf;
    VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    VkFenceCreateInfo fc{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    if (vkCreateCommandPool(d->dev, &pc, nullptr, &d->pool) != VK_SUCCESS) return fail(QString());
    ca.commandPool = d->pool, ca.commandBufferCount = 1;
    if (vkAllocateCommandBuffers(d->dev, &ca, &d->cmd) != VK_SUCCESS || vkCreateFence(d->dev, &fc, nullptr, &d->fence) != VK_SUCCESS)
        return fail(QString());
    return true;
}

QImage FsrSynth::interpolate(const QImage &realIn, const QByteArray &mvIn, bool reset, double frameTimeMs) {
    if (!d->dev) return {};
    const QImage real = realIn.format() == QImage::Format_RGBA8888 ? realIn : realIn.convertToFormat(QImage::Format_RGBA8888);
    if (real.width() != d->W || real.height() != d->H) {
        if (!d->resize(real.width(), real.height())) { d->releaseSize(); return {}; }
        reset = true;
    }
    const int W = d->W, H = d->H;
    const size_t row = size_t(W) * 4;
    // motion first (the staging buffer holds one image at a time)
    if (mvIn.size() == qsizetype(row) * H) std::memcpy(d->map, mvIn.constData(), row * H);
    else std::memset(d->map, 0, row * H);
    d->begin();
    d->copyIn(d->mv, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    if (!d->submit()) return {};
    for (int y = 0; y < H; y++) std::memcpy((char *)d->map + y * row, real.constScanLine(y), row);

    d->begin();
    d->copyIn(d->back, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    const FfxCommandList cl = ffxGetCommandListVK(d->cmd);
    FfxInterface &ffx = d->ffx;
    const FfxResource rDilD = ffx.fpGetResource(&ffx, d->dilD), rDilMv = ffx.fpGetResource(&ffx, d->dilMv), rRec = ffx.fpGetResource(&ffx, d->recD);
    const float dt = float(frameTimeMs);

    FfxFrameInterpolationPrepareDescription pp{};
    pp.commandList = cl, pp.renderSize = {uint32_t(W), uint32_t(H)}, pp.motionVectorScale = {1, 1};
    pp.frameTimeDelta = dt, pp.cameraNear = 0.1f, pp.cameraFar = 1000.f, pp.viewSpaceToMetersFactor = 1, pp.cameraFovAngleVertical = 1;
    pp.depth = d->res(d->depth, L"depth", FFX_RESOURCE_STATE_COMPUTE_READ, false);
    pp.motionVectors = d->res(d->mv, L"mv", FFX_RESOURCE_STATE_COMPUTE_READ, false);
    pp.frameID = d->frameId, pp.dilatedDepth = rDilD, pp.dilatedMotionVectors = rDilMv, pp.reconstructedPrevDepth = rRec;
    pp.cameraUp[1] = 1, pp.cameraRight[0] = 1, pp.cameraForward[2] = 1;
    if (ffxFrameInterpolationPrepare(&d->fi, &pp) != FFX_OK) return {};

    FfxOpticalflowDispatchDescription od{};
    od.commandList = cl, od.color = d->res(d->back, L"back", FFX_RESOURCE_STATE_COMPUTE_READ, false);
    od.reset = reset, od.backbufferTransferFunction = FFX_BACKBUFFER_TRANSFER_FUNCTION_SRGB, od.minMaxLuminance = {0, 1};
    od.opticalFlowVector = ffx.fpGetResource(&ffx, d->ofVec), od.opticalFlowSCD = ffx.fpGetResource(&ffx, d->ofScd);
    if (ffxOpticalflowContextDispatch(&d->of, &od) != FFX_OK) return {};

    FfxFrameInterpolationDispatchDescription fd{};
    fd.commandList = cl, fd.displaySize = {uint32_t(W), uint32_t(H)}, fd.renderSize = fd.displaySize;
    fd.currentBackBuffer = od.color, fd.output = d->res(d->out, L"out", FFX_RESOURCE_STATE_UNORDERED_ACCESS, true);
    fd.interpolationRect = {0, 0, W, H};
    fd.opticalFlowVector = od.opticalFlowVector, fd.opticalFlowSceneChangeDetection = od.opticalFlowSCD;
    fd.opticalFlowBlockSize = 8, fd.opticalFlowScale = {1.f / W, 1.f / H};
    fd.cameraNear = 0.1f, fd.cameraFar = 1000.f, fd.cameraFovAngleVertical = 1, fd.viewSpaceToMetersFactor = 1;
    fd.frameTimeDelta = dt, fd.reset = reset, fd.backBufferTransferFunction = FFX_BACKBUFFER_TRANSFER_FUNCTION_SRGB;
    fd.minMaxLuminance[0] = 0, fd.minMaxLuminance[1] = 1, fd.frameID = d->frameId;
    fd.dilatedDepth = rDilD, fd.dilatedMotionVectors = rDilMv, fd.reconstructedPrevDepth = rRec;
    if (ffxFrameInterpolationDispatch(&d->fi, &fd) != FFX_OK) return {};
    d->frameId++;

    VkBufferImageCopy reg{};
    reg.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, reg.imageExtent = {uint32_t(W), uint32_t(H), 1};
    d->barrier(d->out.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    vkCmdCopyImageToBuffer(d->cmd, d->out.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d->buf, 1, &reg);
    d->barrier(d->out.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
    if (!d->submit() || reset) return {};
    QImage o(W, H, QImage::Format_RGBA8888);
    for (int y = 0; y < H; y++) std::memcpy(o.scanLine(y), (const char *)d->map + y * row, row);
    return o;
}

// The backend's swapchain frame pacing is not built: frames are read back, not presented.
FfxErrorCode ffxSetFrameGenerationConfigToSwapchainVK(FfxFrameGenerationConfig const *) { return FFX_OK; }
