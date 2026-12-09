/* Shared between the native app and the Wine worker (nvngx.dll.exe). Plain C.
 * Messages: fixed 64 bytes, little-endian, over the worker's stdin (app->worker) and stdout (worker->app).
 * Pixels: a shared-memory file in /dev/shm (the worker opens it as Z:\dev\shm\...). */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define LF_PROTO_VERSION 2u
enum { LF_HELLO = 1, LF_FRAME = 2, LF_DONE = 3, LF_ERROR = 4, LF_QUIT = 5 };

#pragma pack(push, 1)
/* Network parameters; intensity is already clamped to <= 1.0 by the app. */
#define LF_MAX_PASSES 3
typedef struct {
    float intensity, local_tone, local_structure, skin_structure;
    uint32_t style, auto_mask, ui_correction;
    uint32_t passes; /* runs of the network over the frame, 1-3 (0 = 1); each extra one has its own history */
} LfNetParams;
typedef struct { uint32_t type, seq; uint32_t a, b, c, d; uint8_t pad[40]; } LfMsgHeader;
/* app->worker; the worker answers LF_HELLO with the same seq once the network is ready */
typedef struct { uint32_t type, seq, version, max_w, max_h; uint8_t pad[44]; } LfHello;
/* app->worker: slot's color (+ mvec) are ready; w*h <= max_w*max_h, images tightly packed (stride w*4).
 * out_w x out_h set asks for DLSS Super Resolution (worker started with --sr), equal to w x h = DLAA; 0 = none. */
typedef struct { uint32_t type, seq, slot, w, h, reset; LfNetParams p; uint32_t out_w, out_h; } LfFrame;
/* worker->app: slot's out is ready */
typedef struct { uint32_t type, seq, slot; float gpu_ms; uint8_t pad[48]; } LfDone;
/* worker->app: fatal; text is a short code (load-dll, exports, arch-pattern, init, create, evaluate, shm, proto) */
typedef struct { uint32_t type, seq; char text[56]; } LfError;
#pragma pack(pop)

#ifdef __cplusplus
static_assert(sizeof(LfFrame) == 64 && sizeof(LfHello) == 64 && sizeof(LfDone) == 64 && sizeof(LfError) == 64 && sizeof(LfMsgHeader) == 64, "64-byte messages");
#else
_Static_assert(sizeof(LfFrame) == 64 && sizeof(LfHello) == 64 && sizeof(LfDone) == 64 && sizeof(LfError) == 64 && sizeof(LfMsgHeader) == 64, "64-byte messages");
#endif

/* Per-slot sub-pixel jitter of the color, in render pixels (DLSS SR's convention), in the header area. */
typedef struct { float x, y; } LfJitter;
static inline size_t lf_jitter_off(uint32_t slot) { return 64u + slot * 16u; }
/* Shared memory: a 4 KiB header area, then 2 slots of color RGBA8 | mvec RG16F | out RGBA8, each max_w*max_h*4. */
static inline size_t lf_slot_bytes(uint32_t mw, uint32_t mh) { return (size_t)mw * mh * 12u; }
static inline size_t lf_shm_bytes(uint32_t mw, uint32_t mh) { return 4096u + 2u * lf_slot_bytes(mw, mh); }
static inline size_t lf_color_off(uint32_t slot, uint32_t mw, uint32_t mh) { return 4096u + slot * lf_slot_bytes(mw, mh); }
static inline size_t lf_mvec_off(uint32_t slot, uint32_t mw, uint32_t mh) { return lf_color_off(slot, mw, mh) + (size_t)mw * mh * 4u; }
static inline size_t lf_out_off(uint32_t slot, uint32_t mw, uint32_t mh) { return lf_mvec_off(slot, mw, mh) + (size_t)mw * mh * 4u; }
