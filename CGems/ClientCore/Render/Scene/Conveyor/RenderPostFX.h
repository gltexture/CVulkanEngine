//
// Created by ded on 04.11.2026.
//
#pragma once

#include <memory>
#include <string_view>

#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client {
    struct CGemsRuntimeContext;
}

namespace cgems::client::vk {
    class CGemsVkBuffer;
    class CGemsVkSampler;
    class CGemsVkPipeline;
    class CGemsVkDescriptorSetLayout;
    class CGemsVkAttachment2D;
    class CGemsVkContext;
    class CGemsVkDescriptorAllocator;
    class CGemsVkCommandBuffer;
}

namespace cgems::client::render {
    constexpr VkFormat COLOR_FORMAT = VK_FORMAT_R16G16B16A16_SFLOAT;
    constexpr std::string_view DESC_ID_ATT = "POST_DESC_ID_ATT";
    constexpr std::string_view DESC_ID_SCREEN_SIZE = "POST_DESC_ID_SCREEN_SIZE";

    constexpr VkClearValue CLEAR_COLOR {
        .color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}
    };

    class CGemsVkPostFXRenderer {
    public:
        CGemsVkPostFXRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const vk::CGemsVkAttachment2D& srcAttachment);
        ~CGemsVkPostFXRenderer();

        CLASS_NO_COPY_NO_MOVE(CGemsVkPostFXRenderer)

        void renderPostFX(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkAttachment2D& srcAttachment) const;

        void onResize(const vk::CGemsVkAttachment2D& srcAttachment);

        [[nodiscard]] const vk::CGemsVkAttachment2D& colorAttachment() const {
            return *_colorAttachment;
        }

    protected:
        void setSrcSizeBuffer() const;
        void createRenderingData();

    private:
        const vk::CGemsVkContext& _context;
        vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
        std::unique_ptr<vk::CGemsVkAttachment2D> _colorAttachment {};
        VkRenderingAttachmentInfo _colorAttachmentInfo {};
        VkRenderingInfo _renderingInfo {};
        std::unique_ptr<vk::CGemsVkSampler> _textureSampler {};
        std::unique_ptr<vk::CGemsVkBuffer> _srcSizeBuffer {};
        std::unique_ptr<vk::CGemsVkPipeline> _postPipeline {};
        std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descriptorSetLayout_texture {};
    };
}
