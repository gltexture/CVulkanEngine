//
// Created by gltex on 07.09.2026.
//

#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkContext;
    class CGemsVkQueue;
    class CGemsVkCommandPool;
}

namespace cgems::client::render::sync {
    class CGemsVkFence;
}

namespace cgems::client::render::vk {
    struct CGemsVkInheritanceInfo {
        const VkFormat depthFormat;
        const std::vector<VkFormat> colorFormats;
        const VkSampleCountFlagBits rasterizationSamples;
    };

    class CGemsVkCommandPool {
    public:
        CGemsVkCommandPool(const CGemsVkContext& context, uint32_t queueFamilyIndex, bool supportReset);
        ~CGemsVkCommandPool();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkCommandPool)

        CGemsVkCommandPool(CGemsVkCommandPool&& other) noexcept
            : _context{other._context}, _vkCommandPool{other._vkCommandPool}, _queueFamilyIndex{other._queueFamilyIndex}, _supportReset{other._supportReset} {
            other._vkCommandPool = VK_NULL_HANDLE;
        }

        void reset() const;

        [[nodiscard]] VkCommandPool vkCommandPool() const {
            return _vkCommandPool;
        }

    private:
        const CGemsVkContext& _context;
        VkCommandPool _vkCommandPool{};
        const uint32_t _queueFamilyIndex;
        const bool _supportReset;
    };

    class CGemsVkCommandBuffer {
    public:
        CGemsVkCommandBuffer(const CGemsVkContext& context, const CGemsVkCommandPool& commandPool, bool primary, bool oneTimeSubmit);
        ~CGemsVkCommandBuffer();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkCommandBuffer)

        CGemsVkCommandBuffer(CGemsVkCommandBuffer&& other) noexcept
        : _context{other._context}, _vkCommandBuffer{other._vkCommandBuffer}, _commandPool{other._commandPool}, _primary(other._primary), _oneTimeSubmit(other._oneTimeSubmit) {
            other._vkCommandBuffer = VK_NULL_HANDLE;
        }

        void beginRecording() const {
            this->beginRecording(nullptr);
        }

        void beginRecording(const CGemsVkInheritanceInfo* inheritance_info) const;

        void endRecording() const;

        void submitAndWait(const CGemsVkQueue& queue) const;

        void reset() const;

        [[nodiscard]] VkCommandBuffer vkCommandBuffer() const {
            return _vkCommandBuffer;
        }

        [[nodiscard]] const CGemsVkCommandPool& commandPool() const {
            return _commandPool;
        }

    private:
        const CGemsVkContext& _context;
        VkCommandBuffer _vkCommandBuffer{};
        const CGemsVkCommandPool& _commandPool;
        const bool _primary;
        const bool _oneTimeSubmit;
    };

    class CGemsVkQueue {
    public:
        explicit CGemsVkQueue(const CGemsVkContext& context, uint32_t queueFamilyIndex, uint32_t queueIndex);

        ~CGemsVkQueue() = default;

        CLASS_NO_COPY(CGemsVkQueue);

        void submitQueue(const std::vector<VkCommandBufferSubmitInfo>& commandSubmitInfos, const std::vector<VkSemaphoreSubmitInfo>* waitSemaphores, const std::vector<VkSemaphoreSubmitInfo>* signalSemaphores,
                         const sync::CGemsVkFence* fence) const;

        [[nodiscard]] VkQueue vkQueue() const {
            return _vkQueue;
        }

        [[nodiscard]] uint32_t queueFamilyIndex() const {
            return _queueFamilyIndex;
        }

    private:
        const CGemsVkContext& _context;
        VkQueue _vkQueue{};
        uint32_t _queueFamilyIndex{};
    };
}
