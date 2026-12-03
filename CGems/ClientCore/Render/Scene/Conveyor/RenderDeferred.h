//
// Created by ded on 11.09.2026.
//

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <source_location>
#include <string>
#include <string_view>
#include <vector>

#include <glm/mat4x4.hpp>
#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/Debug.h"
#include "CommonCore/Utility/IO.h"
#include "CommonCore/Utility/System.h"
#include "ClientCore/Render/Scene/MultipleRenderTargets.h"
#include "ClientCore/Render/Scene/SceneObjects.h"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Transformation.h"

namespace cgems::client::cache {
    class CGemsClientCacheManager;
    class CGemsCacheCollection;
}

namespace cgems::client::camera {
    class CGemsCamera;
}

namespace cgems::client::entity {
    class CGemsSceneEntitiesCollection;
    class CGemsSceneEntity;
}

namespace cgems::client::render {
    class CGemsRenderLoop;
}

namespace cgems::client::transform {
    class CGemsSceneProjection;
}

namespace cgems::client::asset::modelLoad {
    struct CGemsAssetLoadedModelData;
}

namespace cgems::client::asset::modelGen {
    struct CGemsAssetMaterialData;
    struct CGemsAssetModelData;
}

namespace cgems::client::vk {
    class CGemsVkAttachment2D;
    class CGemsVkBuffer;
    class CGemsVkCommandBuffer;
    class CGemsVkContext;
    class CGemsVkDescriptorAllocator;
    class CGemsVkDescriptorSetLayout;
    class CGemsVkPipeline;
    class CGemsVkSampler;
}

namespace cgems::client {
    struct CGemsRuntimeContext;
}

struct CGemsPushConstants {
    glm::mat4 model;
    uint32_t materialId;
};

namespace cgems::client::render {
    namespace context {
        class CGemsDeferredRenderSceneContext {
        public:
            explicit CGemsDeferredRenderSceneContext(const vk::CGemsVkContext& context);

            ~CGemsDeferredRenderSceneContext() = default;

            CLASS_NO_COPY_NO_MOVE(CGemsDeferredRenderSceneContext)

            void loadResources(vk::CGemsVkDescriptorAllocator& descriptorAllocator);

            void renderContext(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkDescriptorAllocator& descriptorAllocator, const entity::CGemsSceneEntitiesCollection& entitiesCollection, const cache::CGemsClientCacheManager& cacheManager,
                               uint32_t currentFrame) const;

            void renderEntities(const vk::CGemsVkCommandBuffer& commandBuffer, const entity::CGemsSceneEntitiesCollection& entitiesCollection, const cache::CGemsClientCacheManager& cacheManager, bool transparent) const;

            void onResize();

            [[nodiscard]] transform::CGemsSceneProjection& projection() {
                return _projection;
            }

            [[nodiscard]] vk::CGemsVkDescriptorSetLayout* descVertexUniformLayout() const {
                return _descVertexUniformLayout.get();
            }

            [[nodiscard]] vk::CGemsVkDescriptorSetLayout* descFragmentStorageLayout() const {
                return _descFragmentStorageLayout.get();
            }

            [[nodiscard]] vk::CGemsVkDescriptorSetLayout* descTextureLayout() const {
                return _descTextureLayout.get();
            }

            [[nodiscard]] vk::CGemsVkBuffer* bufferProjMatrix() const {
                return _bufferProjMatrix.get();
            }

            [[nodiscard]] vk::CGemsVkSampler* textureSampler() const {
                return _textureSampler.get();
            }

            [[nodiscard]] vk::CGemsVkPipeline* renderPipeline() const {
                return _renderPipeline.get();
            }

            [[nodiscard]] camera::CGemsCamera* currentCamera() const {
                return _currentCamera.get();
            }

        private:
            const vk::CGemsVkContext& _context;

            transform::CGemsSceneProjection _projection;

            std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descVertexUniformLayout{};
            std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descFragmentStorageLayout{};
            std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descTextureLayout{};

            std::unique_ptr<vk::CGemsVkSampler> _textureSampler{};

            std::unique_ptr<vk::CGemsVkBuffer> _bufferProjMatrix{};
            std::unique_ptr<std::vector<vk::CGemsVkBuffer>> _bufferViewMatrices{};

            std::unique_ptr<vk::CGemsVkPipeline> _renderPipeline{};

            std::unique_ptr<camera::CGemsCamera> _currentCamera{};
        };
    }

    namespace lpass {
        constexpr inline std::string_view DESC_ID_ATT = "LIGHT_DESC_ID_ATT";
        constexpr VkFormat COLOR_FORMAT {VK_FORMAT_R32G32B32A32_SFLOAT};
        constexpr VkClearValue CLEAR_COLOR {
            .color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}
        };

        class CGemsVkSceneRendererLPass {
        public:
            CGemsVkSceneRendererLPass(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const CGemsMultipleRenderTargets& multipleRenderTargets);
            ~CGemsVkSceneRendererLPass();

            CLASS_NO_COPY(CGemsVkSceneRendererLPass);

            void renderScene(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, uint32_t currentFrame) const;

            void onResize();

            [[nodiscard]] const vk::CGemsVkAttachment2D& colorAttachment() const {
                return *_colorAttachment;
            }

        protected:
            void createRenderingData();

        private:
            const vk::CGemsVkContext& _context;
            vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
            const CGemsMultipleRenderTargets& _multipleRenderTargets;
            std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descTextureLayout{};
            std::unique_ptr<vk::CGemsVkSampler> _textureSampler{};
            std::unique_ptr<vk::CGemsVkAttachment2D> _colorAttachment {};
            VkRenderingAttachmentInfo _vkAttachmentColorInfo {};
            VkRenderingInfo _vkRenderingInfo {};
            std::unique_ptr<vk::CGemsVkPipeline> _renderPipeline{};
        };
    }

    namespace gpass {
        constexpr inline std::string_view SCN_DESC_ID_MAT = "SCN_DESC_ID_MAT";
        constexpr inline std::string_view SCN_DESC_ID_PRJ = "SCN_DESC_ID_PRJ";
        constexpr inline std::string_view SCN_DESC_ID_VIEW = "SCN_DESC_ID_VIEW";
        constexpr inline std::string_view SCN_DESC_ID_TEXT = "SCN_DESC_ID_TEXT";

        constexpr VkClearValue CLEAR_COLOR {
            .color = {.float32 = {0.5f, 0.7f, 0.9f, 1.0f}}
        };
        constexpr VkClearValue CLEAR_DEPTH {
            .depthStencil = {1.0f, 0}
        };

        class CGemsVkSceneRendererGPass {
        public:
            CGemsVkSceneRendererGPass(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, cache::CGemsClientCacheManager& cacheManager);
            ~CGemsVkSceneRendererGPass();

            CLASS_NO_COPY(CGemsVkSceneRendererGPass);

            void renderScene(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, uint32_t currentFrame) const;

            void onResize();

            [[nodiscard]] const context::CGemsDeferredRenderSceneContext& sceneContext() const {
                return _sceneContext;
            }

            [[nodiscard]] context::CGemsDeferredRenderSceneContext& sceneContext() {
                return _sceneContext;
            }

            [[nodiscard]] const entity::CGemsSceneEntitiesCollection& entitiesCollection() const {
                return _entitiesCollection;
            }

            [[nodiscard]] entity::CGemsSceneEntitiesCollection& entitiesCollection() {
                return _entitiesCollection;
            }

            [[nodiscard]] const CGemsMultipleRenderTargets& multipleRenderTargets() const {
                return _multipleRenderTargets;
            }

        protected:
            void createMaterialDescriptors() const;
            void createRenderingData();

        private:
            const vk::CGemsVkContext& _context;
            vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
            cache::CGemsClientCacheManager& _cacheManager;
            CGemsMultipleRenderTargets _multipleRenderTargets;
            context::CGemsDeferredRenderSceneContext _sceneContext;
            entity::CGemsSceneEntitiesCollection _entitiesCollection{};
            std::vector<VkRenderingAttachmentInfo> _vkAttachmentColorInfos {};
            VkRenderingAttachmentInfo _vkAttachmentDepthInfo {};
            VkRenderingInfo _vkRenderingInfo {};
        };
    }

    class CGemsVkSceneRenderer {
    public:
        CGemsVkSceneRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, cache::CGemsClientCacheManager& cacheManager);
        ~CGemsVkSceneRenderer() = default;

        void renderScene(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, uint32_t currentFrame) const;
        void onResize();

        [[nodiscard]] const gpass::CGemsVkSceneRendererGPass& geometryPassRendering() const {
            return _geometryPassRendering;
        }

        [[nodiscard]] const lpass::CGemsVkSceneRendererLPass& lightPassRendering() const {
            return _lightPassRendering;
        }

        static void setViewportAndScissor(const vk::CGemsVkCommandBuffer& commandBuffer, const VkExtent2D extent2D) {
            if (!DEBUG::CHECK(std::source_location::current(), extent2D.width > 0 && extent2D.height > 0, "Cannot set viewport and scissor: extent width or height is zero")) {
                return;
            }

            const VkViewport viewport {
                .x = 0.0F,
                .y = static_cast<float>(extent2D.height),
                .width = static_cast<float>(extent2D.width),
                .height = -static_cast<float>(extent2D.height),
                .minDepth = 0.0F,
                .maxDepth = 1.0F
            };
            vkCmdSetViewport(commandBuffer.vkCommandBuffer(), 0, 1, &viewport);

            const VkRect2D scissor {
                .offset {
                    .x = 0,
                    .y = 0
                },
                .extent = extent2D
            };
            vkCmdSetScissor(commandBuffer.vkCommandBuffer(), 0, 1, &scissor);
        }

        static void setViewport(const vk::CGemsVkCommandBuffer& commandBuffer, const VkExtent2D extent2D) {
            if (!DEBUG::CHECK(std::source_location::current(), extent2D.width > 0 && extent2D.height > 0, "Cannot set viewport: extent width or height is zero")) {
                return;
            }

            const VkViewport viewport {
                .x = 0.0F,
                .y = static_cast<float>(extent2D.height),
                .width = static_cast<float>(extent2D.width),
                .height = -static_cast<float>(extent2D.height),
                .minDepth = 0.0F,
                .maxDepth = 1.0F
            };
            vkCmdSetViewport(commandBuffer.vkCommandBuffer(), 0, 1, &viewport);
        }

        static void setScissor(const vk::CGemsVkCommandBuffer& commandBuffer, const VkExtent2D extent2D) {
            if (!DEBUG::CHECK(std::source_location::current(), extent2D.width > 0 && extent2D.height > 0, "Cannot set viewport: extent width or height is zero")) {
                return;
            }

            const VkRect2D scissor {
                .offset {
                    .x = 0,
                    .y = 0
                },
                .extent = extent2D
            };
            vkCmdSetScissor(commandBuffer.vkCommandBuffer(), 0, 1, &scissor);
        }

    private:
        gpass::CGemsVkSceneRendererGPass _geometryPassRendering;
        lpass::CGemsVkSceneRendererLPass _lightPassRendering;
    };

    inline CGemsVkSceneRenderer::CGemsVkSceneRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, cache::CGemsClientCacheManager& cacheManager)
        : _geometryPassRendering(context, descriptorAllocator, cacheManager), _lightPassRendering(context, descriptorAllocator, _geometryPassRendering.multipleRenderTargets()){
    }

    inline void CGemsVkSceneRenderer::renderScene(CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const uint32_t currentFrame) const {
        this->_geometryPassRendering.renderScene(context, commandBuffer, currentFrame);
        this->_lightPassRendering.renderScene(context, commandBuffer, currentFrame);
    }

    inline void CGemsVkSceneRenderer::onResize() {
        this->_geometryPassRendering.onResize();
        this->_lightPassRendering.onResize();
    }
}
