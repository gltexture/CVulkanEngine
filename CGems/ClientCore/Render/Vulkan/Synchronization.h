//
// Created by gltex on 07.09.2026.
//

#pragma once

#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkContext;
}

namespace cgems::client::render::sync {
    class CGemsVkSemaphore {
    public:
        explicit CGemsVkSemaphore(const vk::CGemsVkContext& context);

        ~CGemsVkSemaphore();

        CLASS_NO_COPY(CGemsVkSemaphore);

        CGemsVkSemaphore(CGemsVkSemaphore&& other) noexcept
            : _context{other._context}, _vkSemaphore{other._vkSemaphore} {
            other._vkSemaphore = VK_NULL_HANDLE;
        }

        [[nodiscard]] VkSemaphore vkSemaphore() const {
            return _vkSemaphore;
        }

    private:
        const vk::CGemsVkContext& _context;
        VkSemaphore _vkSemaphore{};
    };

    class CGemsVkFence {
    public:
        explicit CGemsVkFence(const vk::CGemsVkContext& context, bool signaled);

        ~CGemsVkFence();

        CLASS_NO_COPY(CGemsVkFence);

        CGemsVkFence(CGemsVkFence&& other) noexcept
            : _context{other._context}, _vkFence{other._vkFence} {
            other._vkFence = VK_NULL_HANDLE;
        }

        void wait() const;

        void reset() const;

        [[nodiscard]] VkFence vkFence() const {
            return _vkFence;
        }

    private:
        const vk::CGemsVkContext& _context;
        VkFence _vkFence{};
    };
}
