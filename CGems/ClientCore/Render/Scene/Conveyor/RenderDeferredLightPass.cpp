//
// Created by ded on 17.11.2026.
//

#include "RenderDeferred.h"
#include "ClientCore/Runtime.h"

#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Images.h"
#include "ClientCore/Render/Vulkan/Pipeline.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"

#include "ClientCore/Render/Assets/Shaders.h"
#include "ClientCore/Render/Vulkan/Buffers.h"
#include "ClientCore/Render/Vulkan/Shader.h"

#include "CommonCore/Utility/Functionality.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render::lpass {
    CGemsVkSceneRendererLPass::CGemsVkSceneRendererLPass(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const CGemsMultipleRenderTargets& multipleRenderTargets)
        : _context{context}, _descriptorAllocator{descriptorAllocator}, _multipleRenderTargets{multipleRenderTargets} {
        this->createRenderingData();

        constexpr vk::CGemsVkSamplerInfo samplerInfo{
            ._addressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            ._borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
            ._mipLevels = 1,
            ._anisotropy = true
        };
        this->_textureSampler = std::make_unique<vk::CGemsVkSampler>(this->_context, samplerInfo);

        const vk::CGemsVkShaderModule shaderV = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"scene_light/v.vert"}, VK_SHADER_STAGE_VERTEX_BIT, nullptr);
        const vk::CGemsVkShaderModule shaderF = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"scene_light/f.frag"}, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr);

        this->_descTextureLayout = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context,
            std::initializer_list {
                vk::CGemsLayoutInfo{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, 1, VK_SHADER_STAGE_FRAGMENT_BIT},
                vk::CGemsLayoutInfo{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, 1, VK_SHADER_STAGE_FRAGMENT_BIT}
            }
        );

        const vk::CGemsVkDescriptorSet& descriptorSet = descriptorAllocator.allocateDescriptorSet(DESC_ID_ATT, *this->_descTextureLayout);
        descriptorSet.setImages(fun::packCRefs(multipleRenderTargets.colorAlbedoAttachment().view(), multipleRenderTargets.depthAttachment().view()), *this->_textureSampler, 0);

        const vk::CGemsVkPipelineBuildInfo buildInfo{
            fun::packCRefs(*this->_descTextureLayout),
            fun::packCRefs(shaderV, shaderF),
            {},
            vk::util::emptyVertexStruct(), {COLOR_FORMAT}, true};

        this->_renderPipeline = std::make_unique<vk::CGemsVkPipeline>(this->_context, buildInfo);
    }

    CGemsVkSceneRendererLPass::~CGemsVkSceneRendererLPass() {
        log::info("Destroying lpass scene_geometry renderer");
    }

    void CGemsVkSceneRendererLPass::createRenderingData() {
        this->_colorAttachment = vk::CGemsVkAttachment2D::createSimpleAttachment(this->_context, this->_context.swapChain().vkExtent3D(), COLOR_FORMAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        this->_vkAttachmentColorInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = this->_colorAttachment->view().vkImageView(),
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = CLEAR_COLOR
        };
        this->_vkRenderingInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {
                .offset = {}, .extent = {this->_context.swapChain().vkExtent2D()}
            },
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &this->_vkAttachmentColorInfo,
        };
    }


    void CGemsVkSceneRendererLPass::renderScene(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, uint32_t currentFrame) const {
        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_colorAttachment->image().vkImage(),
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_NONE, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_IMAGE_ASPECT_COLOR_BIT);

        {
            vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_multipleRenderTargets.colorAlbedoAttachment().image().vkImage(),
                VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT,
                VK_IMAGE_ASPECT_COLOR_BIT);

            vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_multipleRenderTargets.depthAttachment().image().vkImage(),
                VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT,
                VK_IMAGE_ASPECT_DEPTH_BIT);
        }

        vkCmdBeginRendering(commandBuffer.vkCommandBuffer(), &this->_vkRenderingInfo);
        vkCmdBindPipeline(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_renderPipeline->vkPipeline());

        CGemsVkSceneRenderer::setViewportAndScissor(commandBuffer, this->_colorAttachment->image().vkExtent2D());

        const std::vector descriptorSets {
            this->_descriptorAllocator.getDescriptorSet(DESC_ID_ATT, 0).vkDescriptorSet(),
        };
        vkCmdBindDescriptorSets(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_renderPipeline->vkPipelineLayout(), 0, static_cast<uint32_t>(descriptorSets.size()), descriptorSets.data(), 0, nullptr);
        vkCmdDraw(commandBuffer.vkCommandBuffer(), 3, 1, 0, 0);
        vkCmdEndRendering(commandBuffer.vkCommandBuffer());
    }

    void CGemsVkSceneRendererLPass::onResize() {
        this->_colorAttachment.reset();
        this->createRenderingData();

        {
            const vk::CGemsVkDescriptorSet& descriptorSet = this->_descriptorAllocator.getDescriptorSet(DESC_ID_ATT, 0);
            descriptorSet.setImages(fun::packCRefs(this->_multipleRenderTargets.colorAlbedoAttachment().view(), this->_multipleRenderTargets.depthAttachment().view()), *this->_textureSampler, 0);
        }
    }
}
