#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "vk_ctx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t mem_type(VkCtx *c, uint32_t bits, VkMemoryPropertyFlags want) {
    VKFN(c, vkGetPhysicalDeviceMemoryProperties);
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(c->pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return UINT32_MAX;
}

bool vk_ctx_create(VkCtx *c, char *err, int errlen) {
    memset(c, 0, sizeof *c);
#ifdef _WIN32
    HMODULE vk = LoadLibraryA("vulkan-1.dll");
    if (!vk) { snprintf(err, errlen, "no-vulkan"); return false; }
    c->gipa = (PFN_vkGetInstanceProcAddr)(void *)GetProcAddress(vk, "vkGetInstanceProcAddr");
#else
    c->gipa = vkGetInstanceProcAddr;
#endif
    PFN_vkCreateInstance vkCreateInstance = (PFN_vkCreateInstance)c->gipa(NULL, "vkCreateInstance");
    VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO, 0, "dlss5-liveflow-worker", 1, 0, 0, VK_API_VERSION_1_3};
    VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, 0, 0, &app};
    if (vkCreateInstance(&ici, 0, &c->inst) != VK_SUCCESS) { snprintf(err, errlen, "no-vulkan"); return false; }
    VKFN(c, vkEnumeratePhysicalDevices); VKFN(c, vkGetPhysicalDeviceProperties); VKFN(c, vkGetPhysicalDeviceQueueFamilyProperties);
    VKFN(c, vkCreateDevice); VKFN(c, vkGetDeviceQueue); VKFN(c, vkCreateCommandPool);
    uint32_t n = 0; vkEnumeratePhysicalDevices(c->inst, &n, NULL);
    if (!n) { snprintf(err, errlen, "no-vulkan"); return false; }
    VkPhysicalDevice pds[8]; if (n > 8) n = 8; vkEnumeratePhysicalDevices(c->inst, &n, pds);
    c->pd = pds[0];
    for (uint32_t i = 0; i < n; i++) { // prefer the NVIDIA card
        VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(pds[i], &pr);
        if (pr.vendorID == 0x10DE) { c->pd = pds[i]; break; }
    }
    uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(c->pd, &qn, NULL);
    VkQueueFamilyProperties qp[16]; if (qn > 16) qn = 16; vkGetPhysicalDeviceQueueFamilyProperties(c->pd, &qn, qp);
    for (c->qfam = 0; c->qfam < qn && !((qp[c->qfam].queueFlags & VK_QUEUE_COMPUTE_BIT) && (qp[c->qfam].queueFlags & VK_QUEUE_GRAPHICS_BIT)); c->qfam++) {}
    if (c->qfam == qn) { snprintf(err, errlen, "no-vulkan"); return false; }
    float prio = 1;
    VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, 0, 0, c->qfam, 1, &prio};
    VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.synchronization2 = VK_TRUE;
    VkPhysicalDeviceVulkan12Features f12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    f12.bufferDeviceAddress = VK_TRUE; f12.timelineSemaphore = VK_TRUE; f12.shaderFloat16 = VK_TRUE; f12.storageBuffer8BitAccess = VK_TRUE;
    VkPhysicalDeviceFeatures2 f2 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f12};
    f2.features.shaderInt64 = VK_TRUE; f2.features.shaderInt16 = VK_TRUE;
    const char *ext[] = {"VK_NVX_binary_import", "VK_NVX_image_view_handle", "VK_KHR_push_descriptor"};
    VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2, 0, 1, &qci, 0, 0, 3, ext, 0};
    if (vkCreateDevice(c->pd, &dci, 0, &c->dev) != VK_SUCCESS) { snprintf(err, errlen, "no-vulkan"); return false; }
    vkGetDeviceQueue(c->dev, c->qfam, 0, &c->queue);
    VkCommandPoolCreateInfo pci = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, 0, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, c->qfam};
    return vkCreateCommandPool(c->dev, &pci, 0, &c->pool) == VK_SUCCESS;
}

bool vk_tex_create(VkCtx *c, VkTex *t, uint32_t w, uint32_t h, VkFormat fmt) {
    VKFN(c, vkCreateImage); VKFN(c, vkGetImageMemoryRequirements); VKFN(c, vkAllocateMemory); VKFN(c, vkBindImageMemory); VKFN(c, vkCreateImageView);
    memset(t, 0, sizeof *t); t->fmt = fmt; t->w = w; t->h = h;
    VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, 0, 0, VK_IMAGE_TYPE_2D, fmt, {w, h, 1}, 1, 1,
        VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_TILING_OPTIMAL,
        VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VK_SHARING_MODE_EXCLUSIVE, 0, 0, VK_IMAGE_LAYOUT_UNDEFINED};
    if (vkCreateImage(c->dev, &ci, 0, &t->img) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(c->dev, t->img, &mr);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, mr.size, mem_type(c, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)};
    if (vkAllocateMemory(c->dev, &ai, 0, &t->mem) != VK_SUCCESS || vkBindImageMemory(c->dev, t->img, t->mem, 0) != VK_SUCCESS) return false;
    VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, 0, 0, t->img, VK_IMAGE_VIEW_TYPE_2D, fmt, {0}, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    return vkCreateImageView(c->dev, &vi, 0, &t->view) == VK_SUCCESS;
}

void vk_tex_destroy(VkCtx *c, VkTex *t) {
    VKFN(c, vkDestroyImageView); VKFN(c, vkDestroyImage); VKFN(c, vkFreeMemory);
    if (t->view) vkDestroyImageView(c->dev, t->view, 0);
    if (t->img) vkDestroyImage(c->dev, t->img, 0);
    if (t->mem) vkFreeMemory(c->dev, t->mem, 0);
    memset(t, 0, sizeof *t);
}

bool vk_buf_create(VkCtx *c, VkHostBuf *b, VkDeviceSize size, bool cached) {
    VKFN(c, vkCreateBuffer); VKFN(c, vkGetBufferMemoryRequirements); VKFN(c, vkAllocateMemory); VKFN(c, vkBindBufferMemory); VKFN(c, vkMapMemory);
    memset(b, 0, sizeof *b); b->size = size;
    VkBufferCreateInfo ci = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, 0, 0, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT};
    if (vkCreateBuffer(c->dev, &ci, 0, &b->buf) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(c->dev, b->buf, &mr);
    const VkMemoryPropertyFlags base = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    uint32_t type = cached ? mem_type(c, mr.memoryTypeBits, base | VK_MEMORY_PROPERTY_HOST_CACHED_BIT) : UINT32_MAX;
    if (type == UINT32_MAX) type = mem_type(c, mr.memoryTypeBits, base); // uncached reads are slow, but correct
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, mr.size, type};
    if (vkAllocateMemory(c->dev, &ai, 0, &b->mem) != VK_SUCCESS || vkBindBufferMemory(c->dev, b->buf, b->mem, 0) != VK_SUCCESS) return false;
    return vkMapMemory(c->dev, b->mem, 0, size, 0, &b->ptr) == VK_SUCCESS;
}

void vk_buf_destroy(VkCtx *c, VkHostBuf *b) {
    VKFN(c, vkDestroyBuffer); VKFN(c, vkFreeMemory);
    if (b->buf) vkDestroyBuffer(c->dev, b->buf, 0);
    if (b->mem) vkFreeMemory(c->dev, b->mem, 0);
    memset(b, 0, sizeof *b);
}

VkCommandBuffer vk_cmd_begin(VkCtx *c) {
    VKFN(c, vkAllocateCommandBuffers); VKFN(c, vkBeginCommandBuffer);
    VkCommandBuffer cb = VK_NULL_HANDLE;
    VkCommandBufferAllocateInfo ai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, c->pool, VK_COMMAND_BUFFER_LEVEL_PRIMARY, 1};
    if (vkAllocateCommandBuffers(c->dev, &ai, &cb) != VK_SUCCESS) return VK_NULL_HANDLE;
    VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, 0, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    vkBeginCommandBuffer(cb, &bi);
    return cb;
}

bool vk_cmd_submit_wait(VkCtx *c, VkCommandBuffer cb) {
    VKFN(c, vkEndCommandBuffer); VKFN(c, vkQueueSubmit); VKFN(c, vkQueueWaitIdle); VKFN(c, vkFreeCommandBuffers);
    bool ok = vkEndCommandBuffer(cb) == VK_SUCCESS;
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO, 0, 0, 0, 0, 1, &cb};
    ok = ok && vkQueueSubmit(c->queue, 1, &si, VK_NULL_HANDLE) == VK_SUCCESS && vkQueueWaitIdle(c->queue) == VK_SUCCESS;
    vkFreeCommandBuffers(c->dev, c->pool, 1, &cb);
    return ok;
}

void vk_barrier(VkCtx *c, VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to) {
    VKFN(c, vkCmdPipelineBarrier);
    VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, 0, VK_ACCESS_MEMORY_WRITE_BIT,
        VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, from, to, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED,
        img, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, 0, 0, 0, 1, &b);
}
