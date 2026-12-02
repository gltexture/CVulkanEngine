//
// Created by ded on 19.11.2026.
//

#include "ImGuiDebugWindow.h"

#include <memory>
#include <vector>

#include <imgui.h>

#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Images.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Scene/MultipleRenderTargets.h"

namespace cgems::client::render::debug::imgui {
    CGemsImguiDebugWindowRenderer::CGemsImguiDebugWindowRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const scene::mrt::CGemsMultipleRenderTargets& multipleRenderTargets)
        : _context(context), _descriptorAllocator(descriptorAllocator), _multipleRenderTargets(multipleRenderTargets) {
        this->_textureLayout = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context, vk::CGemsLayoutInfo {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, 1, VK_SHADER_STAGE_FRAGMENT_BIT});

        const std::vector<vk::CGemsVkDescriptorSet>& descriptorSets = descriptorAllocator.allocateDescriptorSets(DESC_ID_ALBEDO_TEXTURE_IMGUI, 2, *this->_textureLayout);
        const vk::CGemsVkDescriptorSet& _albedoTextureDescriptorSet = descriptorSets.at(0);
        const vk::CGemsVkDescriptorSet& _depthTextureDescriptorSet = descriptorSets.at(1);

        constexpr vk::CGemsVkSamplerInfo samplerInfo{
            ._addressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            ._borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
            ._mipLevels = 1,
            ._anisotropy = true
        };
        this->_textureSampler = std::make_unique<vk::CGemsVkSampler>(this->_context, samplerInfo);

        {
            _albedoTextureDescriptorSet.setImage(multipleRenderTargets.colorAlbedoAttachment().view(), *this->_textureSampler);
            _depthTextureDescriptorSet.setImage(multipleRenderTargets.depthAttachment().view(), *this->_textureSampler);
        }
    }

    CGemsImguiDebugWindowRenderer::~CGemsImguiDebugWindowRenderer() {
    }

    void CGemsImguiDebugWindowRenderer::renderDebugWindow() {
        const vk::CGemsVkDescriptorSet& _albedoTextureDescriptorSet = this->_descriptorAllocator.getDescriptorSet(DESC_ID_ALBEDO_TEXTURE_IMGUI, 0);
        const vk::CGemsVkDescriptorSet& _depthTextureDescriptorSet = this->_descriptorAllocator.getDescriptorSet(DESC_ID_ALBEDO_TEXTURE_IMGUI, 1);

        ImGui::Begin("MRT Debug");
        constexpr ImVec2 imageSize{400.0f, 300.0f};
        ImGui::Text("Albedo");
        ImGui::Image(_albedoTextureDescriptorSet.vkDescriptorSet(), imageSize);
        ImGui::Text("Depth");
        ImGui::Image(_depthTextureDescriptorSet.vkDescriptorSet(), imageSize);
        ImGui::End();
    }

    void CGemsImguiDebugWindowRenderer::onResize() {
        {
            const vk::CGemsVkDescriptorSet& _albedoTextureDescriptorSet = this->_descriptorAllocator.getDescriptorSet(DESC_ID_ALBEDO_TEXTURE_IMGUI, 0);
            const vk::CGemsVkDescriptorSet& _depthTextureDescriptorSet = this->_descriptorAllocator.getDescriptorSet(DESC_ID_ALBEDO_TEXTURE_IMGUI, 1);
            _albedoTextureDescriptorSet.setImage(this->_multipleRenderTargets.colorAlbedoAttachment().view(), *this->_textureSampler);
            _depthTextureDescriptorSet.setImage(this->_multipleRenderTargets.depthAttachment().view(), *this->_textureSampler);
        }
    }

    void createDebugImguiRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const scene::mrt::CGemsMultipleRenderTargets& multipleRenderTargets) {
        ImguiDebugWindowRenderer = std::make_unique<CGemsImguiDebugWindowRenderer>(context, descriptorAllocator, multipleRenderTargets);
    }

    void destroyDebugImguiRenderer() {
        ImguiDebugWindowRenderer.reset();
    }
}
