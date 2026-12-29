#include "ngx_net.h"
#include "arch_override.h"
#include "platform.h"
#include "ngx_param.h"
#include "ngx_sr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ngx_vk.h"

struct NgxNet {
    VkCtx *vk; void *dll; unsigned arch;
    PFN_Create create; PFN_Eval eval; PFN_Release release;
    NgxParam prm; void *feature; uint32_t w, h;
    // Passes 2 and 3 (the original's multi-pass): each its own feature, so each keeps its own history;
    // made on first use. pass k reads pass k-1's result; out and out2 alternate so the last lands in out.
    void *extra[LF_MAX_PASSES - 1];
    bool extra_fresh[LF_MAX_PASSES - 1];
    VkTex color, mvec, out, out2; VkHostBuf up, down; // up: color | mvec, down: out (cached: the CPU reads it)
    uint32_t cw, ch; // feature/texture size >= w,h
    uint32_t max_w, max_h;
    NgxSr *sr; // optional: DLSS Super Resolution after the network
};

NgxNet *ngx_net_open(VkCtx *vk, const char *dll_path, unsigned arch, char *err, int errlen) {
    NgxNet *n = calloc(1, sizeof *n);
    n->vk = vk; n->arch = arch;
    n->dll = dll_open(dll_path);
    if (!n->dll) { snprintf(err, errlen, "load-dll"); free(n); return NULL; }
    PFN_Init_Ext init = (PFN_Init_Ext)dll_sym(n->dll, "NVSDK_NGX_VULKAN_Init_Ext");
    n->create = (PFN_Create)dll_sym(n->dll, "NVSDK_NGX_VULKAN_CreateFeature");
    n->eval = (PFN_Eval)dll_sym(n->dll, "NVSDK_NGX_VULKAN_EvaluateFeature");
    n->release = (PFN_Release)dll_sym(n->dll, "NVSDK_NGX_VULKAN_ReleaseFeature");
    if (!init || !n->create || !n->eval) { snprintf(err, errlen, "exports"); free(n); return NULL; }
    if (!arch_override_arm(n->dll, arch)) { snprintf(err, errlen, "arch-pattern"); free(n); return NULL; }
    ngx_param_init(&n->prm);
    NgxWchar data_dir[260]; ngx_data_dir(data_dir, 260);
    NgxResult r = init(0x1000000ULL, data_dir, vk->inst, vk->pd, vk->dev, 0x15, &n->prm);
    if (NGX_FAILED(r)) { snprintf(err, errlen, "init"); free(n); return NULL; }
    return n;
}

static void drop_size(NgxNet *n) {
    if (n->feature && n->release) n->release(n->feature);
    n->feature = NULL;
    for (int i = 0; i < LF_MAX_PASSES - 1; i++) { if (n->extra[i] && n->release) n->release(n->extra[i]); n->extra[i] = NULL; }
    vk_tex_destroy(n->vk, &n->color); vk_tex_destroy(n->vk, &n->mvec); vk_tex_destroy(n->vk, &n->out); vk_tex_destroy(n->vk, &n->out2);
    vk_buf_destroy(n->vk, &n->up); vk_buf_destroy(n->vk, &n->down);
    n->w = n->h = n->cw = n->ch = 0;
}

static bool make_size(NgxNet *n, uint32_t rw, uint32_t rh);

void ngx_net_set_max(NgxNet *n, uint32_t max_w, uint32_t max_h) { n->max_w = max_w; n->max_h = max_h; }
bool ngx_net_prepare(NgxNet *n) { return n->feature || make_size(n, n->max_w, n->max_h); }
void ngx_net_set_sr(NgxNet *n, NgxSr *sr) { n->sr = sr; }

static bool create_feature(NgxNet *n, void **feature);

static bool make_size(NgxNet *n, uint32_t rw, uint32_t rh) {
    drop_size(n);
    const uint32_t w = rw > n->max_w ? rw : n->max_w, h = rh > n->max_h ? rh : n->max_h;
    VkCtx *c = n->vk;
    if (!vk_tex_create(c, &n->color, w, h, VK_FORMAT_R8G8B8A8_UNORM) || !vk_tex_create(c, &n->mvec, w, h, VK_FORMAT_R16G16_SFLOAT) ||
        !vk_tex_create(c, &n->out, w, h, VK_FORMAT_R8G8B8A8_UNORM) || !vk_tex_create(c, &n->out2, w, h, VK_FORMAT_R8G8B8A8_UNORM) || !vk_buf_create(c, &n->up, (VkDeviceSize)w * h * 8, false) || !vk_buf_create(c, &n->down, (VkDeviceSize)w * h * 4, true))
        return false;
    VkCommandBuffer cb = vk_cmd_begin(c);
    VkTex *all[] = {&n->color, &n->mvec, &n->out, &n->out2};
    for (int i = 0; i < 4; i++) vk_barrier(c, cb, all[i]->img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    if (!vk_cmd_submit_wait(c, cb)) return false;

    n->cw = w; n->ch = h;
    return create_feature(n, &n->feature);
}

// One DLSS NR feature at the current cw x ch.
static bool create_feature(NgxNet *n, void **feature) {
    VkCtx *c = n->vk; const uint32_t w = n->cw, h = n->ch;
    NgxParam *p = &n->prm; ngx_param_clear(p);
    ngx_set_ui(p, "CreationNodeMask", 1); ngx_set_ui(p, "VisibilityNodeMask", 1);
    const char *dims[][2] = {{"DLSSNR.Width", "DLSSNR.Height"}, {"DLSSNR.InputWidth", "DLSSNR.InputHeight"},
                             {"DLSSNR.OutputWidth", "DLSSNR.OutputHeight"}, {"DLSSNR.Output.Width", "DLSSNR.Output.Height"}};
    for (int i = 0; i < 4; i++) { ngx_set_ui(p, dims[i][0], w); ngx_set_ui(p, dims[i][1], h); }
    ngx_set_ui(p, "DLSSNR.Upscaling", 0); ngx_set_f(p, "DLSSNR.Scale", 1.0f); ngx_set_f(p, "DLSSNR.ScalingRatio", 1.0f);
    const char *preset = getenv("LF_NR_PRESET"); // the model: 0 fast, 1 slow
    ngx_set_ui(p, "DLSSNR.Hint.Render.Preset", preset ? (uint32_t)atoi(preset) : 0); ngx_set_ui(p, "DLSS.Feature.Create.Flags", 0);
    VkCommandBuffer cb = vk_cmd_begin(c);
    NgxResult r = n->create(cb, 18 /* DLSS NR */, p, feature);
    vk_cmd_submit_wait(c, cb);
    if (NGX_FAILED(r) || !*feature) { *feature = NULL; return false; }
    return true;
}

#define res ngx_res

static void copy_in(VkCtx *c, VkCommandBuffer cb, VkHostBuf *b, VkDeviceSize off, VkTex *t, uint32_t w, uint32_t h) {
    VKFN(c, vkCmdCopyBufferToImage);
    vk_barrier(c, cb, t->img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkBufferImageCopy r = {off, w, h, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0}, {w, h, 1}};
    vkCmdCopyBufferToImage(cb, b->buf, t->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    vk_barrier(c, cb, t->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
}

bool ngx_net_run(NgxNet *n, uint32_t w, uint32_t h, uint32_t ow, uint32_t oh, LfJitter jitter, const LfNetParams *pp, bool reset,
                 const void *color, const void *mvec, void *out, float *gpu_ms, char *err, int errlen) {
    if ((w > n->cw || h > n->ch) && !make_size(n, w, h)) { snprintf(err, errlen, "create"); drop_size(n); return false; }
    if (w != n->w || h != n->h) reset = true; // new content size inside the same feature
    const bool up = n->sr && ow && oh; // 0 x 0: no DLSS SR; equal sizes: SR as DLAA
    if (!up) { ow = w; oh = h; }
    if (up && (ow > n->max_w || oh > n->max_h || !ngx_sr_prepare(n->sr, w, h, ow, oh))) { snprintf(err, errlen, "sr-create"); return false; }
    const int passes = pp->passes < 1 ? 1 : (pp->passes > LF_MAX_PASSES ? LF_MAX_PASSES : (int)pp->passes);
    for (int k = 1; k < passes; k++)
        if (!n->extra[k - 1]) {
            if (!create_feature(n, &n->extra[k - 1])) { snprintf(err, errlen, "create"); return false; }
            n->extra_fresh[k - 1] = true; // its history starts with this frame
        }
    for (int k = passes; k < LF_MAX_PASSES; k++) n->extra_fresh[k - 1] = true; // left out of this frame: its history is old when it returns
    n->w = w; n->h = h;
    VkCtx *c = n->vk; const size_t plane = (size_t)w * h * 4;
    uint8_t *st = n->up.ptr;
    memcpy(st, color, plane);
    if (mvec) memcpy(st + plane, mvec, plane); else memset(st + plane, 0, plane);

    const double t0 = now_ms();
    VkCommandBuffer cb = vk_cmd_begin(c);
    copy_in(c, cb, &n->up, 0, &n->color, w, h);
    copy_in(c, cb, &n->up, plane, &n->mvec, w, h);
    NgxResult r = 0;
    for (int k = 0; k < passes && !NGX_FAILED(r); k++) {
    // pass k writes out when (passes-1-k) is even, so the last always writes out; it reads color or the pass before
    VkTex *dst = ((passes - 1 - k) % 2 == 0) ? &n->out : &n->out2, *src = k == 0 ? &n->color : (dst == &n->out ? &n->out2 : &n->out);
    if (k > 0) vk_barrier(c, cb, src->img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL); // the pass before is written
    NgxResourceVK rIn = res(src, false), rMv = res(&n->mvec, false), rOut = res(dst, true);
    NgxParam *p = &n->prm; ngx_param_clear(p);
    ngx_set_ptr(p, "DLSSNR.Color", &rIn); ngx_set_ptr(p, "DLSSNR.Output", &rOut); ngx_set_ptr(p, "DLSSNR.MVec", &rMv);
    const char *rects[] = {"Color", "MVec", "Output"};
    for (int i = 0; i < 3; i++) {
        char k[64];
        snprintf(k, sizeof k, "DLSSNR.%sSubrectBaseX", rects[i]); ngx_set_ui(p, k, 0);
        snprintf(k, sizeof k, "DLSSNR.%sSubrectBaseY", rects[i]); ngx_set_ui(p, k, 0);
        snprintf(k, sizeof k, "DLSSNR.%sSubrectWidth", rects[i]); ngx_set_ui(p, k, w);
        snprintf(k, sizeof k, "DLSSNR.%sSubrectHeight", rects[i]); ngx_set_ui(p, k, h);
    }
    ngx_set_f(p, "DLSSNR.MVecScaleX", 1.0f); ngx_set_f(p, "DLSSNR.MVecScaleY", 1.0f);
    const bool fresh = k > 0 && n->extra_fresh[k - 1];
    ngx_set_ui(p, "DLSSNR.Enabled", 1); ngx_set_ui(p, "DLSSNR.Reset", (reset || fresh) ? 1 : 0);
    if (k > 0) n->extra_fresh[k - 1] = false;
    ngx_set_f(p, "DLSSNR.Intensity", pp->intensity > 1.0f ? 1.0f : pp->intensity);
    ngx_set_f(p, "DLSSNR.LocalToneStrength", pp->local_tone);
    ngx_set_f(p, "DLSSNR.LocalStructureStrength", pp->local_structure);
    ngx_set_f(p, "DLSSNR.SkinStructureStrength", pp->skin_structure);
    ngx_set_ui(p, "DLSSNR.UseAutoMask", pp->auto_mask); ngx_set_ui(p, "DLSSNR.Style", pp->style);
    ngx_set_ui(p, "DLSSNR.UICorrection", pp->ui_correction);
    r = n->eval(cb, k == 0 ? n->feature : n->extra[k - 1], p, NULL);
    }
    VkTex *final = &n->out;
    if (!NGX_FAILED(r) && up) {
        vk_barrier(c, cb, n->out.img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL); // the network's result is written
        if (!ngx_sr_record(n->sr, cb, &n->out, &n->mvec, jitter, reset)) r = (NgxResult)0xBAD00000;
        final = ngx_sr_out(n->sr);
    }
    if (!NGX_FAILED(r)) {
        VKFN(c, vkCmdCopyImageToBuffer);
        vk_barrier(c, cb, final->img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy rr = {0, ow, oh, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0}, {ow, oh, 1}};
        vkCmdCopyImageToBuffer(cb, final->img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, n->down.buf, 1, &rr);
        vk_barrier(c, cb, final->img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);
    }
    const bool ok = vk_cmd_submit_wait(c, cb) && !NGX_FAILED(r);
    if (gpu_ms) *gpu_ms = (float)(now_ms() - t0);
    if (!ok) { snprintf(err, errlen, "evaluate"); return false; }
    memcpy(out, n->down.ptr, (size_t)ow * oh * 4);
    return true;
}
