#include "SharedMemory.h"
#include <cstring>
#include <unistd.h>

bool importSharedBuffer(VkPhysicalDevice pd, VkDevice dev, SharedMemory &from, VkBuffer *buf, VkDeviceMemory *mem) {
    *buf = VK_NULL_HANDLE; *mem = VK_NULL_HANDLE;
    VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
    vkGetPhysicalDeviceProperties2(pd, &p2);
    VkExternalMemoryBufferCreateInfo ext{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO, nullptr, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT};
    VkBufferCreateInfo ci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, &ext};
    ci.size = from.size, ci.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    bool ok = from.fd >= 0 && !std::memcmp(id.deviceUUID, from.uuid, VK_UUID_SIZE) && vkCreateBuffer(dev, &ci, nullptr, buf) == VK_SUCCESS;
    if (ok) {
        VkImportMemoryFdInfoKHR in{VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR, nullptr, VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT, from.fd};
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &in, from.allocated, from.type};
        ok = vkAllocateMemory(dev, &ai, nullptr, mem) == VK_SUCCESS;
        if (ok) from.fd = -1; // the driver's now
        ok = ok && vkBindBufferMemory(dev, *buf, *mem, 0) == VK_SUCCESS;
    }
    if (from.fd >= 0) close(from.fd);
    from.fd = -1;
    if (ok) return true;
    if (*buf) vkDestroyBuffer(dev, *buf, nullptr);
    if (*mem) vkFreeMemory(dev, *mem, nullptr);
    *buf = VK_NULL_HANDLE; *mem = VK_NULL_HANDLE;
    return false;
}
