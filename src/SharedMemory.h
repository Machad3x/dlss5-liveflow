#pragma once
#include <vulkan/vulkan.h>
#include <cstdint>

// A buffer of one Vulkan device handed to another device of the same card (VkCompute::createSharedBuffer() makes it).
struct SharedMemory { int fd = -1; VkDeviceSize size = 0, allocated = 0; uint32_t type = 0; uint8_t uuid[VK_UUID_SIZE] = {}; };

// The same memory as a buffer of `dev`; it needs VK_KHR_external_memory_fd. Takes the descriptor in any case.
bool importSharedBuffer(VkPhysicalDevice pd, VkDevice dev, SharedMemory &from, VkBuffer *buf, VkDeviceMemory *mem);
