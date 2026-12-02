#include "RenderDeferred.h"

#include <array>
#include <ranges>
#include <string>
#include <utility>

#include "SceneObjects.h"
#include "Camera/Camera.h"
#include "ClientCore/ClientAPIBridge.h"

#include "ClientCore/Cache/Cache.h"
#include "ClientCore/Runtime.h"
#include "ClientCore/Runtime.h"
#include "ClientCore/Cache/CacheManager.h"

#include "ClientCore/Render/Scene/Camera/Camera.h"
#include "ClientCore/Render/Vulkan/Buffers.h"
#include "ClientCore/Render/Vulkan/Config.hpp"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Pipeline.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/Shader.h"

#include "ClientCore/Render/Assets/Models.h"
#include "ClientCore/Render/Assets/Shaders.h"
#include "ClientCore/Render/Vulkan/Images.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"

#include "CommonCore/Utility/Functionality.h"

namespace cgems::client::render::scene::deferred::context {
    CGemsDeferredRenderSceneContext::CGemsDeferredRenderSceneContext(const vk::CGemsVkContext& context) : _context{context}, _projection({glm::radians(60.0f), 0.1f, 1024.0f, {context.swapChain().vkExtent2D()}}) {
    }

    void CGemsDeferredRenderSceneContext::loadResources(vk::CGemsVkDescriptorAllocator& descriptorAllocator) {
        this->_descVertexUniformLayout = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context, vk::CGemsLayoutInfo {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 0, 1, VK_SHADER_STAGE_VERTEX_BIT});
        this->_descFragmentStorageLayout = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context, vk::CGemsLayoutInfo {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 0, 1, VK_SHADER_STAGE_FRAGMENT_BIT});
        this->_descTextureLayout = std::make_unique<vk::CGemsVkDescriptorSetLayout>(this->_context, vk::CGemsLayoutInfo {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0, renderConfig::MAX_TEXTURES_IN_CACHE, VK_SHADER_STAGE_FRAGMENT_BIT});

        this->_bufferProjMatrix = std::make_unique<vk::CGemsVkBuffer>(vk::buff_util::allocateHostVisibleBuffer(this->_context, descriptorAllocator, sizeof(glm::mat4), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, gpass::DESC_ID_PRJ, *this->_descVertexUniformLayout));
        this->_bufferViewMatrices = std::make_unique<std::vector<vk::CGemsVkBuffer>>(vk::buff_util::allocateHostVisibleBuffers(this->_context, descriptorAllocator, sizeof(glm::mat4), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, renderConfig::MAX_FRAMES_IN_FLIGHT, gpass::DESC_ID_VIEW, *this->_descVertexUniformLayout));
        vk::buff_util::copyMatrixToBuffer(*this->_bufferProjMatrix, this->projection().mat4Projection(), 0);

        constexpr vk::CGemsVkSamplerInfo samplerInfo{
            ._addressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT,
            ._borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK,
            ._mipLevels = 1,
            ._anisotropy = true
        };
        this->_textureSampler = std::make_unique<vk::CGemsVkSampler>(this->_context, samplerInfo);

        const shader::CGemsVkShaderModule shaderV = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"scene_geometry/v.vert"}, VK_SHADER_STAGE_VERTEX_BIT, nullptr);
        const shader::CGemsVkShaderModule shaderF = asset::shaderLoad::compileAndLoadShader(this->_context, io::CGemsResourcePath{"scene_geometry/f.frag"}, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr);

        constexpr vk::CGemsVkPushConstantRange push1 {
            ._stage = VK_SHADER_STAGE_VERTEX_BIT,
            ._offset = 0,
            ._size = sizeof(glm::mat4)
        };
        constexpr vk::CGemsVkPushConstantRange push2 {
            ._stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            ._offset = sizeof(glm::mat4),
            ._size = sizeof(uint32_t)
        };

        const structs::CGemsVkMeshVertexBufferStruct vertexStruct{this->_context};
        const vk::CGemsVkPipelineBuildInfo buildInfo{
            fun::packCRefs(*this->_descVertexUniformLayout, *this->_descVertexUniformLayout, *this->_descFragmentStorageLayout, *this->_descTextureLayout),
            fun::packCRefs(shaderV, shaderF),
            fun::packCRefs(push1, push2),
            vertexStruct.vkPipelineVertexInputStateCreateInfo(), {mrt::ALBEDO_FORMAT}, mrt::DEPTH_FORMAT, true};

        this->_renderPipeline = std::make_unique<vk::CGemsVkPipeline>(this->_context, buildInfo);
        this->_currentCamera = std::make_unique<camera::CGemsCamera>(this->_context);

        {
            ApiBridge->initializeCamera(*this->_currentCamera);
        }
    }

    void CGemsDeferredRenderSceneContext::renderContext(const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkDescriptorAllocator& descriptorAllocator, const entity::CGemsSceneEntitiesCollection& entitiesCollection,
                                            const cache::manager::CGemsClientCacheManager& cacheManager, const uint32_t currentFrame) const {
        std::vector<VkDescriptorSet> descriptorSets{};
        descriptorSets.reserve(3);
        descriptorSets.push_back(descriptorAllocator.getDescriptorSet(gpass::DESC_ID_PRJ, 0).vkDescriptorSet());
        descriptorSets.push_back(descriptorAllocator.getDescriptorSet(gpass::DESC_ID_VIEW, currentFrame).vkDescriptorSet());
        descriptorSets.push_back(descriptorAllocator.getDescriptorSet(gpass::DESC_ID_MAT, 0).vkDescriptorSet());
        descriptorSets.push_back(descriptorAllocator.getDescriptorSet(gpass::DESC_ID_TEXT, 0).vkDescriptorSet());

        vk::buff_util::copyMatrixToBuffer(this->_bufferViewMatrices->at(currentFrame), this->_currentCamera->viewMatrix(), 0);

        vkCmdBindPipeline(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_renderPipeline->vkPipeline());
        vkCmdBindDescriptorSets(commandBuffer.vkCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->_renderPipeline->vkPipelineLayout(), 0, static_cast<uint32_t>(descriptorSets.size()), descriptorSets.data(), 0, nullptr);

        this->renderEntities(commandBuffer, entitiesCollection, cacheManager, false);
        this->renderEntities(commandBuffer, entitiesCollection, cacheManager, true);
    }

    void CGemsDeferredRenderSceneContext::renderEntities(const vk::CGemsVkCommandBuffer& commandBuffer, const entity::CGemsSceneEntitiesCollection& entitiesCollection, const cache::manager::CGemsClientCacheManager& cacheManager, const bool transparent) const {
        for (const auto& entity: entitiesCollection.entities() | std::views::values) {
            const auto& model = cacheManager.caches().modelsCache().getModel(entity.modelId());

            const glm::mat4 modelMat = entity.transform().modelMatrix();
            vkCmdPushConstants(commandBuffer.vkCommandBuffer(), this->_renderPipeline->vkPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(modelMat), &modelMat);
            for (uint32_t j = 0; j < model->meshes().size(); j++) {
                const auto& mesh = model->meshes().at(j);
                const VkBuffer vertexBuffer = mesh.verticesBuffer().vkBuffer();
                constexpr VkDeviceSize offset = 0;

                const std::string materialId = mesh.materialId();
                const structs::CGemsMaterial* material = cacheManager.caches().materialsCache().getMaterial(materialId);
                if (material == nullptr) {
                    log::error("Mesh {} in model '{}' has no material", j, model->id());
                    continue;
                }
                if (material->_hasTransparency != transparent) {
                    continue;
                }
                const uint32_t materialIdx = cacheManager.caches().materialsCache().getPosition(materialId);
                vkCmdPushConstants(commandBuffer.vkCommandBuffer(), this->_renderPipeline->vkPipelineLayout(), VK_SHADER_STAGE_FRAGMENT_BIT, sizeof(modelMat), sizeof(uint32_t), &materialIdx);
                vkCmdBindVertexBuffers(commandBuffer.vkCommandBuffer(), 0, 1, &vertexBuffer, &offset);
                vkCmdBindIndexBuffer(commandBuffer.vkCommandBuffer(), mesh.indicesBuffer().vkBuffer(), 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(commandBuffer.vkCommandBuffer(), mesh.numIndices(), 1, 0, 0, 0);
            }
        }
    }

    void CGemsDeferredRenderSceneContext::onResize() {
        vk::buff_util::copyMatrixToBuffer(*this->_bufferProjMatrix, this->projection().mat4Projection(), 0);
    }
}
