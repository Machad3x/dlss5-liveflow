#pragma once
// NGX's Vulkan types and entry points, declared by hand (the SDK headers are C++).
#include "platform.h"
#include "vk_ctx.h"
#include <stdbool.h>
#include <string.h>

typedef int NgxResult;
#define NGX_FAILED(r) (((r) & 0xFFF00000) == 0xBAD00000)
typedef struct { VkImageView view; VkImage image; VkImageSubresourceRange range; VkFormat format; unsigned width, height; } NgxImageViewInfo;
typedef struct { union { NgxImageViewInfo iv; struct { VkBuffer b; unsigned size; } buf; } res; int type; bool readWrite; } NgxResourceVK;
typedef struct NgxParam NgxParam;
typedef NgxResult (NGXAPI *PFN_Init_Ext)(unsigned long long, const NgxWchar *, VkInstance, VkPhysicalDevice, VkDevice, int, NgxParam *);
typedef NgxResult (NGXAPI *PFN_Create)(VkCommandBuffer, int, NgxParam *, void **);
typedef NgxResult (NGXAPI *PFN_Eval)(VkCommandBuffer, void *, NgxParam *, void *);
typedef NgxResult (NGXAPI *PFN_Release)(void *);

static inline NgxResourceVK ngx_res(VkTex *t, bool rw) {
    NgxResourceVK r; memset(&r, 0, sizeof r);
    r.res.iv.view = t->view; r.res.iv.image = t->img; r.res.iv.format = t->fmt; r.res.iv.width = t->w; r.res.iv.height = t->h;
    r.res.iv.range = (VkImageSubresourceRange){VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    r.readWrite = rw; return r;
}
