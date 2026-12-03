//
// Created by ded on 04.11.2026.
//

#include "RenderPostFX.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "RenderDeferred.h"
#include "ClientCore/Runtime.h"

#include "ClientCore/Render/Vulkan/Buffers.h"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Config.hpp"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Images.h"
#include "ClientCore/Render/Vulkan/Pipeline.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/SpecConstants.h"
#include "ClientCore/Render/Assets/Shaders.h"
#include "ClientCore/Render/Vulkan/Shader.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"

#include "CommonCore/Utility/Functionality.h"
#include "CommonCore/Utility/IO.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render {
    CGemsVkPostFXRenderer::CGemsVkPostFXRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const vk::CGemsVkAttachment2D& srcAttachment)
        : _context(context), _descriptorAllocator(descriptorAllocator) {
        this->createRenderingData();

        this->_textureSampler = std::make_unique<vk::CGemsVkSampler>(this->_context, vk::CGemsVkSamplerInfo {
            VK_SAMPLER_ADDRESS_MODE_REPEAT, VK_BORDER_COLOR_INT_OPAQUE_BLACK, 1, true
        });

        this->_descriptorSetLayout_texture = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context, vk::CGemsLayoutInfo{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, 1, VK_SHADER_STAGE_FRAGMENT_BIT});
        const vk::CGemsVkDescriptorSet& descriptorSet = this->_descriptorAllocator.allocateDescriptorSets(DESC_ID_ATT, 1, *this->_descriptorSetLayout_texture).at(0);
        descriptorSet.setImage(srcAttachment.view(), *this->_textureSampler, 0);

        const vk::CGemsVkDescriptorSetLayout descriptorSetLayout_data {this->_context, vk::CGemsLayoutInfo{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 0, 1, VK_SHADER_STAGE_FRAGMENT_BIT}};
        this->_srcSizeBuffer = std::make_unique<vk::CGemsVkBuffer>(vk::util::allocateHostVisibleBuffer(this->_context, this->_descriptorAllocator, sizeof(glm::vec2), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, DESC_ID_SCREEN_SIZE, descriptorSetLayout_data));
        this->setSrcSizeBuffer();
        
        const vk::CGemsVkSpecConstants<uint32_t> specConst {config::FXAA ? 1 : 0};
        const vk::CGemsVkShaderModule shaderV = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"post/v.vert"}, VK_SHADER_STAGE_VERTEX_BIT, nullptr);
        const vk::CGemsVkShaderModule shaderF = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"post/f.frag"}, VK_SHADER_STAGE_FRAGMENT_BIT, &specConst.vkSpecializationInfo());

        const vk::CGemsVkPipelineBuildInfo buildInfo {
            fun::packCRefs(*this->_descriptorSetLayout_texture, descriptorSetLayout_data),
            fun::packCRefs(shaderV, shaderF),
            {},
            vk::util::emptyVertexStruct(), {COLOR_FORMAT}, false};

        this->_postPipeline = std::make_unique<vk::CGemsVkPipeline>(this->_context, buildInfo);
    }

    CGemsVkPostFXRenderer::~CGemsVkPostFXRenderer() {
        log::info("Destroying postfx scene_geometry renderer");
    }

    void CGemsVkPostFXRenderer::renderPostFX(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkAttachment2D& srcAttachment) const {
        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), srcAttachment.image().vkImage(),
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT);

        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_colorAttachment->image().vkImage(),
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_NONE, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT);

        vkCmdBeginRendering(commandBuffer.vkCommandBuffer(), &this->_renderingInfo);
        vkCmdBindPipeline(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_postPipeline->vkPipeline());

        CGemsVkSceneRenderer::setViewportAndScissor(commandBuffer, this->_context.swapChain().vkExtent2D());

        std::vector<VkDescriptorSet> descriptorSets{};
        descriptorSets.reserve(2);
        descriptorSets.push_back(this->_descriptorAllocator.getDescriptorSet(DESC_ID_ATT, 0).vkDescriptorSet());
        descriptorSets.push_back(this->_descriptorAllocator.getDescriptorSet(DESC_ID_SCREEN_SIZE, 0).vkDescriptorSet());

        vkCmdBindDescriptorSets(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_postPipeline->vkPipelineLayout(), 0, static_cast<uint32_t>(descriptorSets.size()), descriptorSets.data(), 0, nullptr);
        vkCmdDraw(commandBuffer.vkCommandBuffer(), 3, 1, 0, 0);
        vkCmdEndRendering(commandBuffer.vkCommandBuffer());
    }

    void CGemsVkPostFXRenderer::onResize(const vk::CGemsVkAttachment2D& srcAttachment) {
        this->_colorAttachment.reset();
        this->createRenderingData();

        this->_descriptorAllocator.getDescriptorSet(DESC_ID_ATT, 0).setImage(srcAttachment.view(), *this->_textureSampler, 0);
        this->setSrcSizeBuffer();
    }

    void CGemsVkPostFXRenderer::setSrcSizeBuffer() const {
        const vk::CGemsVkBufferMapped mapped{*this->_srcSizeBuffer};
        const glm::vec2 srcSize = {this->_context.swapChain().vkExtent2D().width, this->_context.swapChain().vkExtent2D().height};
        std::memcpy(mapped.data(), &srcSize, sizeof(glm::vec2));
    }

    void CGemsVkPostFXRenderer::createRenderingData() {
        this->_colorAttachment = (vk::CGemsVkAttachment2D::createSimpleAttachment(this->_context, this->_context.swapChain().vkExtent3D(), COLOR_FORMAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT));

        this->_colorAttachmentInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = this->_colorAttachment->view().vkImageView(),
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = CLEAR_COLOR
        };

        this->_renderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {{0, 0}, this->_colorAttachment->image().vkExtent2D()},
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &this->_colorAttachmentInfo
        };
    }
}
