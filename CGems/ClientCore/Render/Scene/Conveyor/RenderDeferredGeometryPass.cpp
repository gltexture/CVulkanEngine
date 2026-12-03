//
// Created by ded on 11.09.2026.
//

#include "RenderDeferred.h"

#include <functional>
#include <ranges>
#include <vector>

#include "../MultipleRenderTargets.h"
#include "ClientCore/ClientAPIBridge.h"
#include "ClientCore/Runtime.h"
#include "ClientCore/Cache/Cache.h"
#include "ClientCore/Cache/CacheManager.h"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Images.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"
#include "ClientCore/Render/Scene/SceneObjects.h"
#include "ClientCore/Render/Assets/Models.h"
#include "CommonCore/Utility/Logging.h"
#include "ClientCore/Render/GLFW/GLFWWindow.h"
#include "ClientCore/Render/Vulkan/Buffers.h"

namespace cgems::client::render::gpass {
    CGemsVkSceneRendererGPass::CGemsVkSceneRendererGPass(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, cache::CGemsClientCacheManager& cacheManager)
        : _context{context}, _descriptorAllocator{descriptorAllocator}, _cacheManager {cacheManager}, _multipleRenderTargets{context}, _sceneContext{context} {
        this->createRenderingData();
        this->_sceneContext.loadResources(this->_descriptorAllocator);
        {
            ApiBridge->initializeSceneEntitiesCollection(this->_entitiesCollection);
            if (auto* ptr = ApiBridge->getHandlersRegistry().renderSceneHandler()) {
                ptr->onInitScene(ApiBridge->getSceneEntities());
            }
        }
        this->createMaterialDescriptors();
    }

    CGemsVkSceneRendererGPass::~CGemsVkSceneRendererGPass() {
        log::info("Destroying gpass scene_geometry renderer");
    }

    void CGemsVkSceneRendererGPass::renderScene(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const uint32_t currentFrame) const {
        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_multipleRenderTargets.colorAlbedoAttachment().image().vkImage(),
                                   VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                   VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                                   VK_ACCESS_2_NONE, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                   VK_IMAGE_ASPECT_COLOR_BIT
        );
        vk::util::imageBarrier(commandBuffer.vkCommandBuffer(), this->_multipleRenderTargets.depthAttachment().image().vkImage(),
                                   VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                                   VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                                   VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                                   VK_IMAGE_ASPECT_DEPTH_BIT
        );

        vkCmdBeginRendering(commandBuffer.vkCommandBuffer(), &this->_vkRenderingInfo);
        CGemsVkSceneRenderer::setViewportAndScissor(commandBuffer, this->_context.swapChain().vkExtent2D());
        this->_sceneContext.renderContext(context, commandBuffer, this->_descriptorAllocator, this->_entitiesCollection, this->_cacheManager, currentFrame);
        vkCmdEndRendering(commandBuffer.vkCommandBuffer());
    }

    void CGemsVkSceneRendererGPass::onResize() {
        this->sceneContext().projection().resize({this->_context.glfwWindow().size().x, this->_context.glfwWindow().size().y});
        this->_multipleRenderTargets.reset();
        this->createRenderingData();
        {
            this->_sceneContext.onResize();
        }
    }

    void CGemsVkSceneRendererGPass::createMaterialDescriptors() const {
        const vk::CGemsVkDescriptorSet& mat_descriptorSet = this->_descriptorAllocator.allocateDescriptorSets(SCN_DESC_ID_MAT, 1, *this->_sceneContext.descFragmentStorageLayout()).front();
        const vk::CGemsVkBuffer& materials = *this->_cacheManager.caches().materialsCache().materialsBuffer();
        mat_descriptorSet.setBuffer(materials, materials.vkRequestedSize(), this->_sceneContext.descFragmentStorageLayout()->layoutInfoArray().front()._binding,
            this->_sceneContext.descFragmentStorageLayout()->layoutInfoArray().front()._descType);

        const auto& texturesMap = this->_cacheManager.caches().texturesCache().indexedTexturesMap();
        std::vector<vk::CGemsImage2DView_CRef> imageViews;
        imageViews.reserve(texturesMap.keys().size());
        for (const auto& key: texturesMap.keys()) {
            imageViews.push_back(std::cref(texturesMap.getValue(key).imageView()));
        }

        const vk::CGemsVkDescriptorSet& txt_descriptorSet = this->_descriptorAllocator.allocateDescriptorSets(SCN_DESC_ID_TEXT, 1, *this->_sceneContext.descTextureLayout()).front();
        txt_descriptorSet.setImagesArray(imageViews, *this->_sceneContext.textureSampler(), 0);
    }

    void CGemsVkSceneRendererGPass::createRenderingData() {
        {
            this->_vkAttachmentColorInfos = {
                {
                    .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                    .imageView = this->_multipleRenderTargets.colorAlbedoAttachment().view().vkImageView(),
                    .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                    .clearValue = CLEAR_COLOR
                }
            };
        }

        {
            this->_vkAttachmentDepthInfo = {
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = this->_multipleRenderTargets.depthAttachment().view().vkImageView(),
                .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = CLEAR_DEPTH
            };
        }

        {
            this->_vkRenderingInfo = {
                .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
                .renderArea = {
                    {}, {this->_context.swapChain().vkExtent2D()}
                },
                .layerCount = 1,
                .colorAttachmentCount = static_cast<uint32_t>(this->_vkAttachmentColorInfos.size()),
                .pColorAttachments = this->_vkAttachmentColorInfos.data(),
                .pDepthAttachment = &this->_vkAttachmentDepthInfo,
            };
        }
    }
}
