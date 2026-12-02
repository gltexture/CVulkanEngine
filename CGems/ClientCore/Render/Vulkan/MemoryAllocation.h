//
// Created by ded on 01.11.2026.
//

#pragma once

#include <vk_mem_alloc.h>
#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkInstance;
    class CGemsVkPhysicalDevice;
    class CGemsVkDevice;
}

namespace cgems::client::render::vk::memalloc {
    class CGemsVmaMemoryAllocator {
    public:
        CGemsVmaMemoryAllocator(const VkInstance& instance, const VkDevice& device, const VkPhysicalDevice& physicalDevice);
        ~CGemsVmaMemoryAllocator();

        CLASS_NO_COPY_NO_MOVE(CGemsVmaMemoryAllocator)

        [[nodiscard]] VmaAllocator vmaAllocator() const {
            return _vmaAllocator;
        }

    private:
        VmaAllocator _vmaAllocator {};
    };
}
