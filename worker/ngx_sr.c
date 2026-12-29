#ifndef _WIN32
#define _GNU_SOURCE // O_PATH
#endif
#include "ngx_sr.h"
#include "ngx_param.h"
#include "ngx_vk.h"
#include <stdio.h>
#include <stdlib.h>

// The NGX core that loads and runs DLSS SR differs between the two builds: the driver's _nvngx.dll under
// Wine, its libnvidia-ngx.so.1 through NVIDIA's SDK on Linux.
#ifdef _WIN32
#include <windows.h>
typedef NgxParam SrParam;
#define sr_ui ngx_set_ui
#define sr_f ngx_set_f
#define sr_ptr ngx_set_ptr
#else
#include "nvsdk_ngx_vk.h"
#include <fcntl.h>
#include <wchar.h>
typedef NVSDK_NGX_Parameter SrParam;
#define sr_ui NVSDK_NGX_Parameter_SetUI
#define sr_f NVSDK_NGX_Parameter_SetF
#define sr_ptr NVSDK_NGX_Parameter_SetVoidPointer
#endif

struct NgxSr {
    VkCtx *vk;
    SrParam *prm; void *feature;
    uint32_t w, h, ow, oh;
    VkTex depth, out;
#ifdef _WIN32
    PFN_Create create; PFN_Eval eval; PFN_Release release;
    NgxParam own;
#endif
};

#ifdef _WIN32
NgxSr *ngx_sr_open(VkCtx *vk, char *err, int errlen) {
    // DLSS SR goes through the driver's NGX core (_nvngx.dll in system32, as games under Proton do),
    // which needs DXVK-NVAPI in the prefix and loads nvngx_dlss.dll from this executable's folder.
    NgxSr *s = calloc(1, sizeof *s);
    s->vk = vk;
    HMODULE dll = LoadLibraryA("_nvngx.dll");
    if (!dll) { snprintf(err, errlen, "sr-load-dll"); free(s); return NULL; }
    typedef struct { const wchar_t *const *path; unsigned len; } PathList;
    typedef struct { void (*cb)(const char *, int, int); int level; bool disable_others; } LogInfo;
    typedef struct { PathList paths; void *internal; LogInfo log; } CommonInfo;
    typedef NgxResult (*PFN_Init)(unsigned long long, const wchar_t *, VkInstance, VkPhysicalDevice, VkDevice, void *, void *, const CommonInfo *, int);
    PFN_Init init = (PFN_Init)(void *)GetProcAddress(dll, "NVSDK_NGX_VULKAN_Init");
    s->create = (PFN_Create)(void *)GetProcAddress(dll, "NVSDK_NGX_VULKAN_CreateFeature");
    s->eval = (PFN_Eval)(void *)GetProcAddress(dll, "NVSDK_NGX_VULKAN_EvaluateFeature");
    s->release = (PFN_Release)(void *)GetProcAddress(dll, "NVSDK_NGX_VULKAN_ReleaseFeature");
    if (!init || !s->create || !s->eval) { snprintf(err, errlen, "sr-exports"); free(s); return NULL; }
    ngx_param_init(&s->own); s->prm = &s->own;
    CommonInfo ci; memset(&ci, 0, sizeof ci);
    wchar_t data_dir[MAX_PATH]; GetTempPathW(MAX_PATH, data_dir);
    HMODULE vkdll = GetModuleHandleA("vulkan-1.dll");
    const NgxResult ir = init(0x1000000ULL, data_dir, vk->inst, vk->pd, vk->dev, (void *)GetProcAddress(vkdll, "vkGetInstanceProcAddr"),
                              (void *)GetProcAddress(vkdll, "vkGetDeviceProcAddr"), &ci, 0x15);
    if (NGX_FAILED(ir)) { fprintf(stderr, "sr init: 0x%08x\n", (unsigned)ir); snprintf(err, errlen, "sr-init"); free(s); return NULL; }
    return s;
}
static void sr_clear(NgxSr *s) { ngx_param_clear(s->prm); }
static NgxResult sr_create(NgxSr *s, VkCommandBuffer cb) { return s->create(cb, 1 /* SuperSampling */, s->prm, &s->feature); }
static NgxResult sr_eval(NgxSr *s, VkCommandBuffer cb) { return s->eval(cb, s->feature, s->prm, NULL); }
static void sr_release(NgxSr *s) { if (s->release) s->release(s->feature); }
#else
// Our NGX project id (src/DlssFg.cpp's): NGX keys its per-application data with it.
#define PROJECT_ID "2642c45a-e8c4-496a-9217-d7ce18cef74c"

NgxSr *ngx_sr_open(VkCtx *vk, char *err, int errlen) {
    // LF_SR_DIR holds NVIDIA's libnvidia-ngx-dlss.so. The SDK loads the driver's NGX core itself.
    static wchar_t dir[32]; // NGX keeps the pointers
    static const wchar_t *paths[1] = {dir};
    static NVSDK_NGX_FeatureCommonInfo info;
    const char *d = getenv("LF_SR_DIR");
    const int fd = d ? open(d, O_PATH | O_DIRECTORY) : -1; // stays open: NGX goes through it
    if (fd < 0) { snprintf(err, errlen, "sr-load-dll"); return NULL; }
    swprintf(dir, sizeof dir / sizeof *dir, L"/proc/self/fd/%d", fd); // NGX cannot open a folder with accents in its name
    info.PathListInfo.Path = paths; info.PathListInfo.Length = 1;
    // stdout carries the app's protocol: NGX must not print there
    info.LoggingInfo.MinimumLoggingLevel = NVSDK_NGX_LOGGING_LEVEL_OFF;
    NVSDK_NGX_Result r = NVSDK_NGX_VULKAN_Init_with_ProjectID(PROJECT_ID, NVSDK_NGX_ENGINE_TYPE_CUSTOM, "1.0", dir, vk->inst, vk->pd, vk->dev,
                                                              vkGetInstanceProcAddr, vkGetDeviceProcAddr, &info, NVSDK_NGX_Version_API);
    if (NVSDK_NGX_FAILED(r)) { fprintf(stderr, "sr init: 0x%08x\n", (unsigned)r); snprintf(err, errlen, "sr-init"); return NULL; }
    NVSDK_NGX_Parameter *caps = NULL; int available = 0, why = 0;
    r = NVSDK_NGX_VULKAN_GetCapabilityParameters(&caps);
    if (!NVSDK_NGX_FAILED(r) && caps) {
        NVSDK_NGX_Parameter_GetI(caps, NVSDK_NGX_Parameter_SuperSampling_Available, &available);
        NVSDK_NGX_Parameter_GetI(caps, NVSDK_NGX_Parameter_SuperSampling_FeatureInitResult, &why);
        NVSDK_NGX_VULKAN_DestroyParameters(caps);
    }
    NgxSr *s = calloc(1, sizeof *s);
    s->vk = vk;
    if (!available || NVSDK_NGX_FAILED(NVSDK_NGX_VULKAN_AllocateParameters(&s->prm)) || !s->prm) {
        fprintf(stderr, "sr unavailable: capabilities 0x%08x, feature 0x%08x\n", (unsigned)r, (unsigned)why);
        snprintf(err, errlen, "sr-init"); free(s); return NULL;
    }
    return s;
}
static void sr_clear(NgxSr *s) { (void)s; } // NGX's own parameters keep what the core put there; ours are set anew each time
static NgxResult sr_create(NgxSr *s, VkCommandBuffer cb) { return (NgxResult)NVSDK_NGX_VULKAN_CreateFeature(cb, NVSDK_NGX_Feature_SuperSampling, s->prm, (NVSDK_NGX_Handle **)&s->feature); }
static NgxResult sr_eval(NgxSr *s, VkCommandBuffer cb) { return (NgxResult)NVSDK_NGX_VULKAN_EvaluateFeature_C(cb, s->feature, s->prm, NULL); }
static void sr_release(NgxSr *s) { NVSDK_NGX_VULKAN_ReleaseFeature(s->feature); }
#endif

static void drop(NgxSr *s) {
    if (s->feature) sr_release(s);
    s->feature = NULL;
    vk_tex_destroy(s->vk, &s->depth); vk_tex_destroy(s->vk, &s->out);
    s->w = s->h = s->ow = s->oh = 0;
}

// DLSS's own quality mode for the ratio, so its internal tuning and default model match
// (Ultra Performance 33% -> L, Performance 50% -> M, Balanced 58% / Quality 67% -> K).
static int perf_quality(uint32_t w, uint32_t ow) {
    const float r = (float)w / (float)ow;
    return r < 0.42f ? 3 : r < 0.54f ? 0 : r < 0.62f ? 1 : r < 0.84f ? 2 : 5; // UltraPerformance 33%
}

bool ngx_sr_prepare(NgxSr *s, uint32_t w, uint32_t h, uint32_t ow, uint32_t oh) {
    if (s->feature && w == s->w && h == s->h && ow == s->ow && oh == s->oh) return true;
    drop(s);
    VkCtx *c = s->vk;
    if (!vk_tex_create(c, &s->depth, w, h, VK_FORMAT_R32_SFLOAT) || !vk_tex_create(c, &s->out, ow, oh, VK_FORMAT_R8G8B8A8_UNORM)) { drop(s); return false; }
    VKFN(c, vkCmdClearColorImage);
    VkCommandBuffer cb = vk_cmd_begin(c);
    vk_barrier(c, cb, s->depth.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    vk_barrier(c, cb, s->out.img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    const VkClearColorValue depth_far = {{1.0f, 0, 0, 0}}; const VkImageSubresourceRange all = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdClearColorImage(cb, s->depth.img, VK_IMAGE_LAYOUT_GENERAL, &depth_far, 1, &all);
    vk_barrier(c, cb, s->depth.img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
    sr_clear(s); SrParam *p = s->prm;
    sr_ui(p, "CreationNodeMask", 1); sr_ui(p, "VisibilityNodeMask", 1);
    sr_ui(p, "Width", w); sr_ui(p, "Height", h); sr_ui(p, "OutWidth", ow); sr_ui(p, "OutHeight", oh);
    sr_ui(p, "PerfQualityValue", (unsigned)perf_quality(w, ow));
    sr_ui(p, "DLSS.Feature.Create.Flags", 1u << 1 /* MVLowRes */ | 1u << 6 /* AutoExposure */);
    sr_ui(p, "DLSS.Enable.Output.Subrects", 0);
    // The SR model: 0 lets DLSS pick per mode (K for Quality/Balanced, M for Performance); 10-13 = J, K, L, M.
    const char *pr = getenv("LF_SR_PRESET"); const unsigned preset = pr ? (unsigned)atoi(pr) : 0;
    const char *modes[] = {"DLAA", "Quality", "Balanced", "Performance", "UltraPerformance"};
    for (int i = 0; i < 5; i++) { char k[64]; snprintf(k, sizeof k, "DLSS.Hint.Render.Preset.%s", modes[i]); sr_ui(p, k, preset); }
    const NgxResult r = sr_create(s, cb);
    const bool ok = vk_cmd_submit_wait(c, cb);
    if (!ok || NGX_FAILED(r) || !s->feature) { fprintf(stderr, "sr create: 0x%08x\n", (unsigned)r); s->feature = NULL; drop(s); return false; }
    s->w = w; s->h = h; s->ow = ow; s->oh = oh;
    return true;
}

bool ngx_sr_record(NgxSr *s, VkCommandBuffer cb, VkTex *in, VkTex *mvec, LfJitter jitter, bool reset) {
    NgxResourceVK rIn = ngx_res(in, false), rMv = ngx_res(mvec, false), rD = ngx_res(&s->depth, false), rOut = ngx_res(&s->out, true);
    sr_clear(s); SrParam *p = s->prm;
    sr_ptr(p, "Color", &rIn); sr_ptr(p, "MotionVectors", &rMv); sr_ptr(p, "Depth", &rD); sr_ptr(p, "Output", &rOut);
    // LfJitter is where the sample sits inside the pixel; DLSS wants the offset that moves it back to the
    // centre (the opposite sign, measured: +6 dB PSNR against -1 dB with the other one).
    sr_f(p, "Jitter.Offset.X", -jitter.x); sr_f(p, "Jitter.Offset.Y", -jitter.y);
    sr_f(p, "MV.Scale.X", 1.0f); sr_f(p, "MV.Scale.Y", 1.0f);
    sr_ui(p, "Reset", reset ? 1 : 0); sr_f(p, "Sharpness", 0);
    sr_ui(p, "DLSS.Render.Subrect.Dimensions.Width", s->w); sr_ui(p, "DLSS.Render.Subrect.Dimensions.Height", s->h);
    return !NGX_FAILED(sr_eval(s, cb));
}

VkTex *ngx_sr_out(NgxSr *s) { return &s->out; }
