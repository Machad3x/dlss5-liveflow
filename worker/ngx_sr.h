#pragma once
#include "vk_ctx.h"
#include <stdbool.h>
#include <stdint.h>
#include "lf_protocol.h"

// DLSS Super Resolution (nvngx_dlss.dll) taking the DLSS 5 result up to the window's size.
// A screen capture has no depth and no jitter: depth is a constant plane, jitter is 0, and the
// motion vectors are the app's own estimate at the render size.
typedef struct NgxSr NgxSr;
// Under Wine it needs nvngx_dlss.dll next to this executable and DXVK-NVAPI in the prefix (DXVK_ENABLE_NVAPI=1);
// on Linux, libnvidia-ngx-dlss.so in LF_SR_DIR and, under Mesa's NVK, dlssg-open's NVML shim.
// On failure returns NULL and writes one of: sr-load-dll, sr-exports, sr-init.
NgxSr *ngx_sr_open(VkCtx *vk, char *err, int errlen);
// Makes the feature and the output for w x h -> ow x oh (recreated when either changes, ~0.3 s).
bool ngx_sr_prepare(NgxSr *s, uint32_t w, uint32_t h, uint32_t ow, uint32_t oh);
// Records the upscale of in (w x h, its top-left) into cb; the result is ngx_sr_out(s), ow x oh.
bool ngx_sr_record(NgxSr *s, VkCommandBuffer cb, VkTex *in, VkTex *mvec, LfJitter jitter, bool reset);
VkTex *ngx_sr_out(NgxSr *s);
