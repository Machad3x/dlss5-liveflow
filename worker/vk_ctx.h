#pragma once
#ifdef _WIN32
#define VK_NO_PROTOTYPES
#endif
#include <vulkan/vulkan.h>
#include <stdbool.h>

typedef struct {
    PFN_vkGetInstanceProcAddr gipa;
    VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue queue; uint32_t qfam; VkCommandPool pool;
} VkCtx;
typedef struct { VkImage img; VkImageView view; VkDeviceMemory mem; VkFormat fmt; uint32_t w, h; } VkTex;
typedef struct { VkBuffer buf; VkDeviceMemory mem; void *ptr; VkDeviceSize size; } VkHostBuf;

#define VKFN(ctx, name) PFN_##name name = (PFN_##name)(ctx)->gipa((ctx)->inst, #name)

bool vk_ctx_create(VkCtx *c, char *err, int errlen); // device with the NVX extensions the network needs
bool vk_tex_create(VkCtx *c, VkTex *t, uint32_t w, uint32_t h, VkFormat fmt);
void vk_tex_destroy(VkCtx *c, VkTex *t);
bool vk_buf_create(VkCtx *c, VkHostBuf *b, VkDeviceSize size, bool cached); // host-visible, coherent, mapped; cached for GPU->CPU reads
void vk_buf_destroy(VkCtx *c, VkHostBuf *b);
VkCommandBuffer vk_cmd_begin(VkCtx *c);
bool vk_cmd_submit_wait(VkCtx *c, VkCommandBuffer cb);
void vk_barrier(VkCtx *c, VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to);
