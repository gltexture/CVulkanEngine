//
// Created by ded on 06.11.2026.
//

#pragma once
#include <memory>
#include <string_view>
#include <vulkan/vulkan_core.h>

#include "client/render/vulkan_config.hpp"
#include "core/utility/system.h"

namespace cgems::client::render::scene::context {
    class CGemsSceneContext;
}

namespace cgems::client::render::vk {
    class CGemsVkDescriptorSetLayout;
    class CGemsVkPipeline;
    class CGemsVkSampler;
    class CGemsVkCommandBuffer;
    class CGemsVkAttachment2D;
    class CGemsVkDescriptorAllocator;
    class CGemsVkContext;
}

namespace cgems::client::render::scene::swapchain {
    constexpr std::string_view DESC_ID_ATT = "FWD_DESC_ID_ATT";

    constexpr VkClearValue CLEAR_COLOR {
        .color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}
    };

    class CGemsVkSwapchainRenderer {
    public:
        CGemsVkSwapchainRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const vk::CGemsVkAttachment2D& srcAttachment);
        ~CGemsVkSwapchainRenderer();

        CLASS_NO_COPY_NO_MOVE(CGemsVkSwapchainRenderer)

        void renderSwapchain(const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkAttachment2D& srcAttachment, uint32_t imageIndex, uint32_t graphicQueueFamilyIndex, uint32_t presentationQueueFamilyIndex) const;

        void onResize(const vk::CGemsVkAttachment2D& srcAttachment);

    protected:
        void createRenderingData();

    private:
        const vk::CGemsVkContext& _context;
        vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
        std::array<VkRenderingAttachmentInfo, renderConfig::SWAP_CHAIN_IMAGES> _vkColorAttachmentsInfoArray {};
        std::array<VkRenderingInfo, renderConfig::SWAP_CHAIN_IMAGES> _vkRenderingInfoArray {};
        std::unique_ptr<vk::CGemsVkSampler> _textureSampler {};
        std::unique_ptr<vk::CGemsVkPipeline> _swapchainPipeline {};
        std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descriptorSetLayout_texture {};
    };
}
