//
// Created by ded on 16.11.2026.
//

#pragma once

#include <memory>

#include <vulkan/vulkan_core.h>

#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkAttachment2D;
}

namespace cgems::client::render::scene::mrt {
    constexpr VkFormat ALBEDO_FORMAT {VK_FORMAT_R16G16B16A16_SFLOAT};
    constexpr VkFormat DEPTH_FORMAT {VK_FORMAT_D32_SFLOAT};

    class CGemsMultipleRenderTargets {
    public:
        explicit CGemsMultipleRenderTargets(const vk::CGemsVkContext& context);
        ~CGemsMultipleRenderTargets() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsMultipleRenderTargets);

        void reset();

        [[nodiscard]] const vk::CGemsVkAttachment2D& colorAlbedoAttachment() const {
            return *_colorAlbedoAttachment;
        }

        [[nodiscard]] const vk::CGemsVkAttachment2D& depthAttachment() const {
            return *_depthAttachment;
        }

        [[nodiscard]] VkExtent3D extent3D() const {
            return {this->_context.swapChain().vkExtent2D().width, this->_context.swapChain().vkExtent2D().height, 1};
        }

        [[nodiscard]] VkExtent2D extent2D() const {
            return this->_context.swapChain().vkExtent2D();
        }

    protected:
        void createPtrs();

    private:
        const vk::CGemsVkContext& _context;
        std::unique_ptr<vk::CGemsVkAttachment2D> _colorAlbedoAttachment {};
        std::unique_ptr<vk::CGemsVkAttachment2D> _depthAttachment {};
    };
}
