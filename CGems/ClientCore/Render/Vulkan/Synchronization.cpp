//
// Created by gltex on 07.09.2026.
//

#include "Synchronization.h"

#include "ClientCore/Render/Vulkan/RenderCore.h"

namespace cgems::client::render::sync {
    CGemsVkSemaphore::CGemsVkSemaphore(const vk::CGemsVkContext& context) : _context{context} {
        constexpr VkSemaphoreCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        };
        vk::util::vkCheck(vkCreateSemaphore(this->_context.device().vkDevice(), &createInfo, nullptr, &this->_vkSemaphore), "Failed to create semaphore");
    }

    CGemsVkSemaphore::~CGemsVkSemaphore() {
        if (this->_vkSemaphore != VK_NULL_HANDLE) {
            vkDestroySemaphore(this->_context.device().vkDevice(), this->_vkSemaphore, nullptr);
            this->_vkSemaphore = VK_NULL_HANDLE;
        }
    }

    CGemsVkFence::CGemsVkFence(const vk::CGemsVkContext& context, const bool signaled) : _context{context} {
        const uint32_t sign = signaled ? VK_FENCE_CREATE_SIGNALED_BIT : 0;
        const VkFenceCreateInfo vk_fence_create_info{
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = sign,
        };
        vk::util::vkCheck(vkCreateFence(this->_context.device().vkDevice(), &vk_fence_create_info, nullptr, &this->_vkFence), "Failed to create fence");
    }

    CGemsVkFence::~CGemsVkFence() {
        if (this->_vkFence != VK_NULL_HANDLE) {
            vkDestroyFence(this->_context.device().vkDevice(), this->_vkFence, nullptr);
            this->_vkFence = VK_NULL_HANDLE;
        }
    }

    void CGemsVkFence::wait() const {
        vkWaitForFences(this->_context.device().vkDevice(), 1, &this->_vkFence, true, UINT64_MAX);
    }

    void CGemsVkFence::reset() const {
        vkResetFences(this->_context.device().vkDevice(), 1, &this->_vkFence);
    }
}
