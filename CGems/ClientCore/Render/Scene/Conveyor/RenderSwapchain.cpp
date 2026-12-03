//
// Created by ded on 06.11.2026.
//

#include "RenderSwapchain.h"

#include <vector>

#include "RenderDeferred.h"
#include "ClientCore/Runtime.h"

#include "ClientCore/Render/Vulkan/Buffers.h"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Images.h"
#include "ClientCore/Render/Vulkan/Pipeline.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Assets/Shaders.h"
#include "ClientCore/Render/Vulkan/Shader.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"

#include "CommonCore/Utility/Functionality.h"
#include "CommonCore/Utility/IO.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render {
    CGemsVkSwapchainRenderer::CGemsVkSwapchainRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const vk::CGemsVkAttachment2D& srcAttachment)
        : _context(context), _descriptorAllocator(descriptorAllocator) {
        this->createRenderingData();

        this->_textureSampler = std::make_unique<vk::CGemsVkSampler>(this->_context, vk::CGemsVkSamplerInfo {
            VK_SAMPLER_ADDRESS_MODE_REPEAT, VK_BORDER_COLOR_INT_OPAQUE_BLACK, 1, true
        });

        this->_descriptorSetLayout_texture = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context, vk::CGemsLayoutInfo{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, 1, VK_SHADER_STAGE_FRAGMENT_BIT});
        const vk::CGemsVkDescriptorSet& descriptorSet = this->_descriptorAllocator.allocateDescriptorSets(FWD_DESC_ID_ATT, 1, *this->_descriptorSetLayout_texture).at(0);
        descriptorSet.setImage(srcAttachment.view(), *this->_textureSampler, 0);

        const vk::CGemsVkShaderModule shaderV = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"swapchain/v.vert"}, VK_SHADER_STAGE_VERTEX_BIT, nullptr);
        const vk::CGemsVkShaderModule shaderF = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"swapchain/f.frag"}, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr);

        const vk::CGemsVkPipelineBuildInfo buildInfo{
            fun::packCRefs(*this->_descriptorSetLayout_texture),
            fun::packCRefs(shaderV, shaderF),
            {},
            vk::util::emptyVertexStruct(), {this->_context.surface().vkFormat()}, false};

        this->_swapchainPipeline = std::make_unique<vk::CGemsVkPipeline>(this->_context, buildInfo);
    }

    CGemsVkSwapchainRenderer::~CGemsVkSwapchainRenderer() {
        log::info("Destroying swapchain scene_geometry renderer");
    }

    void CGemsVkSwapchainRenderer::renderSwapchain(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkAttachment2D& srcAttachment, const uint32_t imageIndex, const uint32_t graphicQueueFamilyIndex, const uint32_t presentationQueueFamilyIndex) const {
        const bool differentQueueFamilies {graphicQueueFamilyIndex != presentationQueueFamilyIndex};
        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_context.swapChain().imageViews().at(imageIndex).vkImage(),
        VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_PIPELINE_STAGE_2_NONE, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_ACCESS_2_NONE, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                differentQueueFamilies ? presentationQueueFamilyIndex : VK_QUEUE_FAMILY_IGNORED, differentQueueFamilies ? graphicQueueFamilyIndex : VK_QUEUE_FAMILY_IGNORED,
                VK_IMAGE_ASPECT_COLOR_BIT);

        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), srcAttachment.image().vkImage(),
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
        VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_SHADER_READ_BIT,
        VK_IMAGE_ASPECT_COLOR_BIT);

        vkCmdBeginRendering(commandBuffer.vkCommandBuffer(), &this->_vkRenderingInfoArray.at(imageIndex));
        vkCmdBindPipeline(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_swapchainPipeline->vkPipeline());

        CGemsVkSceneRenderer::setViewportAndScissor(commandBuffer, this->_context.swapChain().vkExtent2D());

        std::vector<VkDescriptorSet> descriptorSets{};
        descriptorSets.reserve(1);
        descriptorSets.push_back(this->_descriptorAllocator.getDescriptorSet(FWD_DESC_ID_ATT, 0).vkDescriptorSet());

        vkCmdBindDescriptorSets(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_swapchainPipeline->vkPipelineLayout(), 0, static_cast<uint32_t>(descriptorSets.size()), descriptorSets.data(), 0, nullptr);
        vkCmdDraw(commandBuffer.vkCommandBuffer(), 3, 1, 0, 0);
        vkCmdEndRendering(commandBuffer.vkCommandBuffer());

        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_context.swapChain().imageViews().at(imageIndex).vkImage(),
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE,
            differentQueueFamilies ? graphicQueueFamilyIndex : VK_QUEUE_FAMILY_IGNORED, differentQueueFamilies ? presentationQueueFamilyIndex : VK_QUEUE_FAMILY_IGNORED,
            VK_IMAGE_ASPECT_COLOR_BIT);
    }

    void CGemsVkSwapchainRenderer::onResize(const vk::CGemsVkAttachment2D& srcAttachment) {
        this->createRenderingData();
        const vk::CGemsVkDescriptorSet& descriptorSet = this->_descriptorAllocator.getDescriptorSet(FWD_DESC_ID_ATT, 0);
        descriptorSet.setImage(srcAttachment.view(), *this->_textureSampler, 0);
    }

    void CGemsVkSwapchainRenderer::createRenderingData() {
        for (uint32_t i = 0; i < this->_vkColorAttachmentsInfoArray.size(); i++) {
            this->_vkColorAttachmentsInfoArray[i] = {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = this->_context.swapChain().imageViews().at(i).vkImageView(),
                .imageLayout = VK_IMAGE_LAYOUT_ATTACHMENT_OPTIMAL_KHR,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = SWAPCHAIN_CLEAR_COLOR
            };
        }

        for (uint32_t i = 0; i < this->_vkRenderingInfoArray.size(); i++) {
            this->_vkRenderingInfoArray[i] = {
                .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                .renderArea = {
                        {}, {this->_context.swapChain().vkExtent2D().width, this->_context.swapChain().vkExtent2D().height}
                },
                .layerCount = 1,
                .colorAttachmentCount = 1,
                .pColorAttachments = &this->_vkColorAttachmentsInfoArray[i]
            };
        }
    }
}
