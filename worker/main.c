// nvngx.dll.exe - runs NVIDIA's DLSS 5 network (nvngx_dlssnr.dll) for the Linux Live Flow app.
//   --selftest <dll> <in.ppm> <out.ppm> [passes [sr-factor]]  one image through the network (and DLSS SR); prints SELFTEST OK/FAIL
//   --serve <dll> [--sr] <shm-path>       serve frames over stdin/stdout (common/lf_protocol.h); --sr: DLSS Super Resolution
// The name must contain "nvngx.dll": the network refuses any other caller.
// The same code also builds as dlss5-net, a Linux program that needs no Wine (platform.h); there DLSS SR is NVIDIA's
// Linux library, in the folder LF_SR_DIR names.
#include "ngx_net.h"
#include "ngx_param.h"
#include "platform.h"
#include "shm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned gpu_arch(void) {
    const char *a = getenv("LF_GPU_ARCH");
    return a ? (unsigned)strtoul(a, NULL, 0) : 0x170;
}

static unsigned char *read_ppm(const char *path, uint32_t *w, uint32_t *h) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    int mx; unsigned char *rgba = NULL;
    if (fscanf(f, "P6 %u %u %d", w, h, &mx) == 3 && mx == 255 && *w && *h && *w <= 8192 && *h <= 8192) {
        fgetc(f);
        size_t n = (size_t)*w * *h; unsigned char *rgb = malloc(n * 3); rgba = malloc(n * 4);
        if (fread(rgb, 3, n, f) == n)
            for (size_t i = 0; i < n; i++) { rgba[i*4] = rgb[i*3]; rgba[i*4+1] = rgb[i*3+1]; rgba[i*4+2] = rgb[i*3+2]; rgba[i*4+3] = 255; }
        else { free(rgba); rgba = NULL; }
        free(rgb);
    }
    fclose(f); return rgba;
}

static void write_ppm(const char *path, const unsigned char *rgba, uint32_t w, uint32_t h) {
    FILE *f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6\n%u %u\n255\n", w, h);
    for (size_t i = 0; i < (size_t)w * h; i++) fwrite(rgba + i * 4, 1, 3, f);
    fclose(f);
}

static int selftest(const char *dll, const char *in, const char *outp, unsigned passes, unsigned up) {
    char err[64] = "";
    uint32_t w, h; unsigned char *px = read_ppm(in, &w, &h);
    if (!px) { printf("SELFTEST FAIL input\n"); return 2; }
    VkCtx vk; NgxNet *n;
    if (!vk_ctx_create(&vk, err, sizeof err) || !(n = ngx_net_open(&vk, dll, gpu_arch(), err, sizeof err))) {
        printf("SELFTEST FAIL %s\n", err); return 3;
    }
    const uint32_t ow = w * (up ? up : 1), oh = h * (up ? up : 1);
    if (up > 1) {
        NgxSr *sr = ngx_sr_open(&vk, err, sizeof err);
        if (!sr) { printf("SELFTEST FAIL %s\n", err); return 3; }
        ngx_net_set_sr(n, sr); ngx_net_set_max(n, ow, oh);
    }
    const LfNetParams natural = {1.0f, 0.5f, 1.0f, -1.0f, 1, 1, 0, passes};
    unsigned char *out = malloc((size_t)ow * oh * 4); float ms = 0;
    for (int pass = 0; pass < 3; pass++) // temporal network: let it settle, time the last pass
        if (!ngx_net_run(n, w, h, up > 1 ? ow : 0, up > 1 ? oh : 0, (LfJitter){0, 0}, &natural, pass == 0, px, NULL, out, &ms, err, sizeof err)) { printf("SELFTEST FAIL %s\n", err); return 4; }
    double diff = 0;
    if (ow == w) for (size_t i = 0; i < (size_t)w * h * 4; i++) if (i % 4 != 3) diff += abs((int)out[i] - (int)px[i]);
    write_ppm(outp, out, ow, oh);
    printf("SELFTEST OK mean_diff=%.2f ms=%.2f passes=%u\n", diff / ((double)w * h * 3), ms, passes);
    return 0;
}

static bool read_msg(void *m) { return fread(m, 64, 1, stdin) == 1; }
static void write_msg(const void *m) { fwrite(m, 64, 1, stdout); fflush(stdout); }
static int fail(uint32_t seq, const char *code) {
    LfError e = {LF_ERROR, seq, {0}};
    snprintf(e.text, sizeof e.text, "%s", code);
    write_msg(&e);
    return 5;
}

static int serve(const char *dll, const char *shm_path, bool with_sr) {
    binary_stdio();
    LfHello h;
    if (!read_msg(&h) || h.type != LF_HELLO || h.version != LF_PROTO_VERSION || !h.max_w || !h.max_h || h.max_w > 8192 || h.max_h > 8192)
        return fail(0, "proto");
    uint8_t *shm = shm_map(shm_path, lf_shm_bytes(h.max_w, h.max_h));
    if (!shm) return fail(h.seq, "shm");
    char err[64] = ""; VkCtx vk; NgxNet *n;
    if (!vk_ctx_create(&vk, err, sizeof err) || !(n = ngx_net_open(&vk, dll, gpu_arch(), err, sizeof err))) return fail(h.seq, err);
    ngx_net_set_max(n, h.max_w, h.max_h);
    NgxSr *sr = NULL;
    if (with_sr) {
        sr = ngx_sr_open(&vk, err, sizeof err);
        if (!sr) return fail(h.seq, err);
        ngx_net_set_sr(n, sr);
    }
#ifndef _WIN32
    // before the hello, while the app can still fall back to Wine: the network, and DLSS SR at a typical ratio
    if (!ngx_net_prepare(n)) return fail(h.seq, "create");
    if (sr && !ngx_sr_prepare(sr, (h.max_w * 2 + 2) / 3, (h.max_h * 2 + 2) / 3, h.max_w, h.max_h)) return fail(h.seq, "sr-create");
#endif
    write_msg(&h);
    for (;;) {
        LfMsgHeader m;
        if (!read_msg(&m) || m.type == LF_QUIT) return 0; // EOF: the app is gone
        if (m.type != LF_FRAME) return fail(m.seq, "proto");
        const LfFrame *f = (const LfFrame *)&m;
        const uint32_t ow = f->out_w ? f->out_w : f->w, oh = f->out_h ? f->out_h : f->h;
        if (f->slot > 1 || !f->w || !f->h || f->w > h.max_w || f->h > h.max_h || ow > h.max_w || oh > h.max_h) return fail(f->seq, "proto");
        LfDone d = {LF_DONE, f->seq, f->slot, 0, {0}};
        LfJitter jit; memcpy(&jit, shm + lf_jitter_off(f->slot), sizeof jit);
        if (!ngx_net_run(n, f->w, f->h, f->out_w, f->out_h, jit, &f->p, f->reset != 0, shm + lf_color_off(f->slot, h.max_w, h.max_h),
                         shm + lf_mvec_off(f->slot, h.max_w, h.max_h), shm + lf_out_off(f->slot, h.max_w, h.max_h),
                         &d.gpu_ms, err, sizeof err))
            return fail(f->seq, err);
        write_msg(&d);
    }
}

int main(int argc, char **argv) {
    g_ngx_trace = getenv("LF_TRACE") && getenv("LF_TRACE")[0] == '1';
    if (argc >= 5 && argc <= 7 && !strcmp(argv[1], "--selftest"))
        return selftest(argv[2], argv[3], argv[4], argc >= 6 ? (unsigned)atoi(argv[5]) : 1, argc == 7 ? (unsigned)atoi(argv[6]) : 1);
    // the app appends the shm path last: --serve <dll> [--sr] <shm-path>
    if (argc == 4 && !strcmp(argv[1], "--serve")) return serve(argv[2], argv[3], false);
    if (argc == 5 && !strcmp(argv[1], "--serve") && !strcmp(argv[3], "--sr")) return serve(argv[2], argv[4], true);
    fprintf(stderr, "usage: nvngx.dll.exe --selftest <dll> <in.ppm> <out.ppm> [passes [sr-factor]] | --serve <dll> [--sr] <shm-path>\n");
    return 1;
}
