#pragma once
// The part of Apex Neural Rendering's C API (libanr.so, API 1.0.0) this app uses, declared by hand: the SDK is
// downloaded by the user and is not part of this repository. Layouts checked against SDK 0.2.1's headers.
#include <vulkan/vulkan.h>
#include <cstdint>

namespace anr {
inline constexpr uint32_t kApiVersion = 1u << 22; // 1.0.0
enum Feature : int { FeatureSr = 1, FeatureFg = 3 };
enum : uint32_t { BitSr = 1, BitFg = 4 };              // of features_mask
enum : uint32_t { FlagMvLowRes = 1u << 1 };            // of CreateDesc::flags; no IsHdr: colour is display-referred
inline constexpr int kBackendVulkan = 2, kTransferSrgb = 1, kLogWarn = 2, kResourceImage = 3;

struct Extent { uint32_t w = 0, h = 0; };
struct Rect { uint32_t x = 0, y = 0, w = 0, h = 0; };
struct Float2 { float x = 0, y = 0; };
struct Resource {
    int kind = 0; uint32_t format = 0; void *handle = nullptr; uint64_t image = 0, view = 0;
    uint32_t w = 0, h = 0, mip = 0, layer = 0, layout = 0, aspect = 0; uint64_t bufferSize = 0;
};
struct ExtensionQuery {
    uint32_t size = sizeof(ExtensionQuery); const void *next = nullptr; uint32_t features = 0;
    void *instance = nullptr, *physicalDevice = nullptr, *getInstanceProcAddr = nullptr;
    const char *assetDir = nullptr, *pathTable = nullptr;
};
struct ExtensionList {
    uint32_t size = sizeof(ExtensionList); void *next = nullptr; uint32_t minApi = 0;
    const char *const *instanceRequired = nullptr; uint32_t instanceRequiredCount = 0;
    const char *const *deviceRequired = nullptr; uint32_t deviceRequiredCount = 0;
    const char *const *deviceOptional = nullptr; uint32_t deviceOptionalCount = 0;
};
struct InitDesc {
    uint32_t size = sizeof(InitDesc); const void *next = nullptr; uint32_t apiVersion = kApiVersion; int backend = kBackendVulkan;
    uint64_t appId = 0; const char *appName = nullptr;
    const char *assetDir = nullptr, *programDir = nullptr, *kernelDir = nullptr, *portableKernelDir = nullptr, *adapterDir = nullptr,
               *fgAdapterDir = nullptr, *pathTable = nullptr, *sizeTable = nullptr;
    int logLevel = kLogWarn; void (*log)(int level, const char *message, void *user) = nullptr; void *logUser = nullptr;
    void *d3d12Device = nullptr;
    void *instance = nullptr, *physicalDevice = nullptr, *device = nullptr, *getInstanceProcAddr = nullptr, *getDeviceProcAddr = nullptr;
    const char *const *instanceExtensions = nullptr; uint32_t instanceExtensionCount = 0;
    const char *const *deviceExtensions = nullptr; uint32_t deviceExtensionCount = 0;
    uint32_t vkFlags = 0; // left at 0: taken from the extensions
    uint32_t flags = 0;
};
struct Caps {
    uint32_t size = sizeof(Caps); void *next = nullptr; int feature = 0; uint32_t supported = 0, maxGenerated = 0;
    uint32_t flipMetering = 0, flipMeteringBackend = 0; float minScale = 0, maxScale = 0; uint32_t vendor = 0, deviceId = 0;
    char gpu[128] = {}, architecture[64] = {}, path[64] = {}, reason[256] = {};
};
struct CreateDesc {
    uint32_t size = sizeof(CreateDesc); const void *next = nullptr; int feature = 0; void *commandBuffer = nullptr;
    Extent render, output; int quality = 3; uint32_t flags = 0;
    const char *model = nullptr, *programPath = nullptr, *executionPath = nullptr;
    float srNear = 0.1f, srFar = 10000.0f;
    uint32_t fgFormat = 0; int fgTransfer = 0; float fgNits = 80.0f; uint32_t fgMaxGenerated = 5, fgNoSceneCut = 0;
    float fgCutDegrees = 45.0f; uint32_t fgHudlessCheck = 0; int fgModelSize = 0;
};
struct SrEval {
    uint32_t size = sizeof(SrEval); const void *next = nullptr;
    Resource color, depth, motion, output, exposure, reactive, transparency;
    Extent colorAt, depthAt, motionAt, outputAt, render;
    Float2 jitter, motionScale{1, 1}; float preExposure = 1, exposureScale = 1, cameraNear = 0, cameraFar = 0;
    uint32_t hasProjection = 0; float projection[16] = {};
    uint32_t reset = 0, hasFlags = 0, flags = 0;
};
struct FgEval {
    uint32_t size = sizeof(FgEval); const void *next = nullptr;
    Resource backbuffer, depth, motion, interpolated, hudless, ui, real, disable;
    Extent backbufferAt, hudlessAt; Rect depthRect, motionRect;
    uint32_t count = 1, index = 1; float t = 0; uint64_t frameId = 0;
    Float2 motionScale{1, 1}, jitter; float cameraNear = 0.1f, cameraFar = 1000.0f; int transfer = 0;
    uint32_t hdr = 0, depthInverted = 0, depthInfinite = 0, motionJittered = 0, invertX = 0, invertY = 0, reset = 0, backbufferHud = 0;
    uint32_t hasClip = 0; float clipToPrev[16] = {}, prevToClip[16] = {};
    uint32_t hasBasis = 0; float right[3] = {}, up[3] = {}, forward[3] = {};
    uint32_t *disabled = nullptr;
};
using Context = struct ContextT *;
using Handle = struct HandleT *;
struct Interface {
    uint32_t size = sizeof(Interface), apiVersion = 0;
    void *getApiVersion = nullptr;
    const char *(*resultString)(int) = nullptr;
    const char *(*lastError)(Context) = nullptr;
    int (*requiredExtensions)(const ExtensionQuery *, ExtensionList *) = nullptr;
    int (*init)(const InitDesc *, Context *) = nullptr;
    int (*shutdown)(Context) = nullptr;
    int (*capabilities)(Context, int feature, Caps *) = nullptr;
    void *optimalSettings = nullptr;
    int (*createFeature)(Context, const CreateDesc *, Handle *) = nullptr;
    int (*destroyFeature)(Context, Handle) = nullptr;
    void *featureInfo = nullptr;
    int (*evaluateSr)(Context, Handle, void *commandBuffer, const SrEval *) = nullptr;
    void *evaluateRr = nullptr;
    int (*evaluateFg)(Context, Handle, void *commandBuffer, const FgEval *) = nullptr;
    void *rest[16] = {}; // evaluate, and the pacer and presenter the app has its own of
};
using GetInterface = int (*)(uint32_t apiVersion, Interface *);
static_assert(sizeof(void *) == 8);
} // namespace anr
