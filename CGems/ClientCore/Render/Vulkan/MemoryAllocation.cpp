//
// Created by ded on 01.11.2026.
//

#include "MemoryAllocation.h"

#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "CommonCore/Utility/Logging.h"

#define VMA_STATIC_VULKAN_FUNCTIONS 1
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0

namespace cgems::client::render::vk::memalloc {
    CGemsVmaMemoryAllocator::CGemsVmaMemoryAllocator(const VkInstance& instance, const VkDevice& device, const VkPhysicalDevice& physicalDevice) {
        constexpr VmaVulkanFunctions vulkanFunctions {
            .vkGetInstanceProcAddr = &vkGetInstanceProcAddr,
            .vkGetDeviceProcAddr = &vkGetDeviceProcAddr
        };
        const VmaAllocatorCreateInfo allocatorCreateInfo {
            .flags = VMA_ALLOCATOR_CREATE_EXT_MEMORY_BUDGET_BIT | VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
            .physicalDevice = physicalDevice,
            .device = device,
            .pVulkanFunctions = &vulkanFunctions,
            .instance = instance,
            .vulkanApiVersion = CGEMS_VK_API_VER,
        };

        util::vkCheck(vmaCreateAllocator(&allocatorCreateInfo, &this->_vmaAllocator), "Failed to create VMA allocator");
        log::info("Created VMA");
    }

    CGemsVmaMemoryAllocator::~CGemsVmaMemoryAllocator() {
        if (this->_vmaAllocator != VK_NULL_HANDLE) {
            vmaDestroyAllocator(this->_vmaAllocator);
            this->_vmaAllocator = VK_NULL_HANDLE;
            log::info("Destroyed VMA");
        }
    }
}
