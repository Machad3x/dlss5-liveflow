#pragma once
#include "lf_protocol.h"
#include "vk_ctx.h"
#include "ngx_sr.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct NgxNet NgxNet;

// Loads nvngx_dlssnr.dll, arms the architecture override and starts NGX on `vk`.
// On failure returns NULL and writes one of: load-dll, exports, arch-pattern, init.
NgxNet *ngx_net_open(VkCtx *vk, const char *dll_path, unsigned arch, char *err, int errlen);
// The feature is created once at max_w x max_h; smaller frames run as a subrect (same output, cost
// follows the subrect), so window resizes never recreate it (~250 ms each).
void ngx_net_set_max(NgxNet *n, uint32_t max_w, uint32_t max_h);
// Creates the feature at that size now instead of on the first frame, so that a refusal shows at the start.
bool ngx_net_prepare(NgxNet *n);
// With sr set, a frame whose ow x oh is larger than w x h goes through DLSS Super Resolution after the network.
void ngx_net_set_sr(NgxNet *n, NgxSr *sr);
// One network pass. color is tightly packed RGBA8 (w*4 per row), out RGBA8 at ow x oh (0 x 0 = w x h without DLSS SR);
// mvec is RG16F (w*4 per row) or NULL for no motion. ow x oh must fit max. Recreates the feature when w/h change. Writes "create" or "evaluate" on failure.
// jitter: where this frame's color was sampled inside each pixel (see LfJitter); {0,0} for none.
bool ngx_net_run(NgxNet *n, uint32_t w, uint32_t h, uint32_t ow, uint32_t oh, LfJitter jitter, const LfNetParams *p, bool reset,
                 const void *color, const void *mvec, void *out, float *gpu_ms, char *err, int errlen);
