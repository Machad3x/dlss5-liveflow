#include <windows.h>
#include "ngx_sr.h"
#include "ngx_param.h"
#include "ngx_vk.h"
#include <stdio.h>
#include <stdlib.h>

struct NgxSr {
    VkCtx *vk; HMODULE dll;
    PFN_Create create; PFN_Eval eval; PFN_Release release;
    NgxParam prm; void *feature;
    uint32_t w, h, ow, oh;
    VkTex depth, out;
};

NgxSr *ngx_sr_open(VkCtx *vk, char *err, int errlen) {
    // DLSS SR goes through the driver's NGX core (_nvngx.dll in system32, as games under Proton do),
    // which needs DXVK-NVAPI in the prefix and loads nvngx_dlss.dll from this executable's folder.
    NgxSr *s = calloc(1, sizeof *s);
    s->vk = vk;
    s->dll = LoadLibraryA("_nvngx.dll");
    if (!s->dll) { snprintf(err, errlen, "sr-load-dll"); free(s); return NULL; }
    typedef struct { const wchar_t *const *path; unsigned len; } PathList;
    typedef struct { void (*cb)(const char *, int, int); int level; bool disable_others; } LogInfo;
    typedef struct { PathList paths; void *internal; LogInfo log; } CommonInfo;
    typedef NgxResult (*PFN_Init)(unsigned long long, const wchar_t *, VkInstance, VkPhysicalDevice, VkDevice, void *, void *, const CommonInfo *, int);
    PFN_Init init = (PFN_Init)(void *)GetProcAddress(s->dll, "NVSDK_NGX_VULKAN_Init");
    s->create = (PFN_Create)(void *)GetProcAddress(s->dll, "NVSDK_NGX_VULKAN_CreateFeature");
    s->eval = (PFN_Eval)(void *)GetProcAddress(s->dll, "NVSDK_NGX_VULKAN_EvaluateFeature");
    s->release = (PFN_Release)(void *)GetProcAddress(s->dll, "NVSDK_NGX_VULKAN_ReleaseFeature");
    if (!init || !s->create || !s->eval) { snprintf(err, errlen, "sr-exports"); free(s); return NULL; }
    ngx_param_init(&s->prm);
    CommonInfo ci; memset(&ci, 0, sizeof ci);
    wchar_t data_dir[MAX_PATH]; GetTempPathW(MAX_PATH, data_dir);
    HMODULE vkdll = GetModuleHandleA("vulkan-1.dll");
    const NgxResult ir = init(0x1000000ULL, data_dir, vk->inst, vk->pd, vk->dev, (void *)GetProcAddress(vkdll, "vkGetInstanceProcAddr"),
                              (void *)GetProcAddress(vkdll, "vkGetDeviceProcAddr"), &ci, 0x15);
    if (NGX_FAILED(ir)) { fprintf(stderr, "sr init: 0x%08x\n", (unsigned)ir); snprintf(err, errlen, "sr-init"); free(s); return NULL; }
    return s;
}

static void drop(NgxSr *s) {
    if (s->feature && s->release) s->release(s->feature);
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
    NgxParam *p = &s->prm; ngx_param_clear(p);
    ngx_set_ui(p, "CreationNodeMask", 1); ngx_set_ui(p, "VisibilityNodeMask", 1);
    ngx_set_ui(p, "Width", w); ngx_set_ui(p, "Height", h); ngx_set_ui(p, "OutWidth", ow); ngx_set_ui(p, "OutHeight", oh);
    ngx_set_ui(p, "PerfQualityValue", (unsigned)perf_quality(w, ow));
    ngx_set_ui(p, "DLSS.Feature.Create.Flags", 1u << 1 /* MVLowRes */ | 1u << 6 /* AutoExposure */);
    ngx_set_ui(p, "DLSS.Enable.Output.Subrects", 0);
    // The SR model: 0 lets DLSS pick per mode (K for Quality/Balanced, M for Performance); 10-13 = J, K, L, M.
    const char *pr = getenv("LF_SR_PRESET"); const unsigned preset = pr ? (unsigned)atoi(pr) : 0;
    const char *modes[] = {"DLAA", "Quality", "Balanced", "Performance", "UltraPerformance"};
    for (int i = 0; i < 5; i++) { char k[64]; snprintf(k, sizeof k, "DLSS.Hint.Render.Preset.%s", modes[i]); ngx_set_ui(p, k, preset); }
    const NgxResult r = s->create(cb, 1 /* SuperSampling */, p, &s->feature);
    const bool ok = vk_cmd_submit_wait(c, cb);
    if (!ok || NGX_FAILED(r) || !s->feature) { fprintf(stderr, "sr create: 0x%08x\n", (unsigned)r); s->feature = NULL; drop(s); return false; }
    s->w = w; s->h = h; s->ow = ow; s->oh = oh;
    return true;
}

bool ngx_sr_record(NgxSr *s, VkCommandBuffer cb, VkTex *in, VkTex *mvec, LfJitter jitter, bool reset) {
    NgxResourceVK rIn = ngx_res(in, false), rMv = ngx_res(mvec, false), rD = ngx_res(&s->depth, false), rOut = ngx_res(&s->out, true);
    NgxParam *p = &s->prm; ngx_param_clear(p);
    ngx_set_ptr(p, "Color", &rIn); ngx_set_ptr(p, "MotionVectors", &rMv); ngx_set_ptr(p, "Depth", &rD); ngx_set_ptr(p, "Output", &rOut);
    // LfJitter is where the sample sits inside the pixel; DLSS wants the offset that moves it back to the
    // centre (the opposite sign, measured: +6 dB PSNR against -1 dB with the other one).
    ngx_set_f(p, "Jitter.Offset.X", -jitter.x); ngx_set_f(p, "Jitter.Offset.Y", -jitter.y);
    ngx_set_f(p, "MV.Scale.X", 1.0f); ngx_set_f(p, "MV.Scale.Y", 1.0f);
    ngx_set_ui(p, "Reset", reset ? 1 : 0); ngx_set_f(p, "Sharpness", 0);
    ngx_set_ui(p, "DLSS.Render.Subrect.Dimensions.Width", s->w); ngx_set_ui(p, "DLSS.Render.Subrect.Dimensions.Height", s->h);
    return !NGX_FAILED(s->eval(cb, s->feature, p, NULL));
}

VkTex *ngx_sr_out(NgxSr *s) { return &s->out; }
