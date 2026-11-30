//
// Created by ded on 14.09.2026.
//

#pragma once

#include <string>
#include <unordered_map>

#include "../render/scene/vulkan_render_structs.h"
#include "client/render/vulkan_commands.h"
#include "core/utility/collections.hpp"
#include "client/render/assets/asset_textures.h"

namespace cgems::client::render::asset {
    namespace modelGen {
        struct CGemsAssetMaterialData;
        struct CGemsAssetModelData;
    }

    struct CGemsAssetImageSrc;
}

namespace cgems::client::render::vk {
    class CGemsVkCommandBuffer;
    class CGemsVkContext;
}

namespace cgems::client::cache {
    inline constexpr uint32_t MAT_BUFFER_SIZE = sizeof(glm::vec4) + sizeof(uint32_t) * 4;

    class CGemsModelsCache {
    public:
        explicit CGemsModelsCache(const render::vk::CGemsVkContext& context)
            : _context{context} {
        }

        ~CGemsModelsCache();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsModelsCache)

        void loadModels(const std::vector<render::asset::modelGen::CGemsAssetModelData>& models, const render::vk::CGemsVkCommandPool& commandPool, const render::vk::CGemsVkQueue& queue);

        [[nodiscard]] const render::structs::CGemsModel* getModel(std::string_view id) const;

        [[nodiscard]] const std::unordered_map<std::string, render::structs::CGemsModel>& modelsMap() const {
            return _modelsMap;
        }

    private:
        const render::vk::CGemsVkContext& _context;
        std::unordered_map<std::string, render::structs::CGemsModel> _modelsMap;
    };

    class CGemsTexturesCache {
    public:
        explicit CGemsTexturesCache(const render::vk::CGemsVkContext& context)
            : _context{context} {
        }

        ~CGemsTexturesCache();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsTexturesCache)

        void transitTextures(const render::vk::CGemsVkCommandPool& commandPool, const render::vk::CGemsVkQueue& queue);

        const render::asset::CGemsAssetTexture2D& loadTexture(const std::string& id, const render::asset::CGemsAssetImageSrc& srcImage, const VkFormat& format);
        const render::asset::CGemsAssetTexture2D& loadTexture(const std::string& id, const std::filesystem::path& texturePath, const VkFormat& format, bool genMipMaps);

        [[nodiscard]] const render::asset::CGemsAssetTexture2D* getTexture(const std::string& id) const {
            return this->_indexedTexturesMap.tryGetValue(id);
        }

        [[nodiscard]] const collection::IndexedMap<std::string, render::asset::CGemsAssetTexture2D>& indexedTexturesMap() const {
            return _indexedTexturesMap;
        }

        [[nodiscard]] int32_t getPosition(const std::string& id) const;

    private:
        const render::vk::CGemsVkContext& _context;
        collection::IndexedMap<std::string, render::asset::CGemsAssetTexture2D> _indexedTexturesMap{};
    };


    class CGemsMaterialsCache {
    public:
        explicit CGemsMaterialsCache(const render::vk::CGemsVkContext& context)
            : _context{context} {
        }

        ~CGemsMaterialsCache();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsMaterialsCache)

        void loadMaterials(std::vector<render::asset::modelGen::CGemsAssetMaterialData>& materials, CGemsTexturesCache& texturesCache, const render::vk::CGemsVkCommandPool& commandPool, const render::vk::CGemsVkQueue& queue);

        [[nodiscard]] const render::structs::CGemsMaterial* getMaterial(const std::string& id) const;

        [[nodiscard]] const collection::IndexedMap<std::string, render::structs::CGemsMaterial>& indexedMaterialsMap() const {
            return _indexedMaterialsMap;
        }

        [[nodiscard]] const render::vk::CGemsVkBuffer* materialsBuffer() const {
            return _materialsBuffer.get();
        }

        [[nodiscard]] uint32_t getPosition(const std::string& id) const;

    private:
        const render::vk::CGemsVkContext& _context;
        collection::IndexedMap<std::string, render::structs::CGemsMaterial> _indexedMaterialsMap{};
        std::unique_ptr<render::vk::CGemsVkBuffer> _materialsBuffer;
    };


    class CGemsCacheCollection {
    public:
        explicit CGemsCacheCollection(const render::vk::CGemsVkContext& context)
            : _context{context}, _modelCache{context}, _texturesCache{context}, _materialsCache{context} {
        }

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsCacheCollection)

        [[nodiscard]] CGemsModelsCache& modelsCache() {
            return _modelCache;
        }

        [[nodiscard]] const CGemsModelsCache& modelsCache() const {
            return _modelCache;
        }

        [[nodiscard]] CGemsTexturesCache& texturesCache() {
            return _texturesCache;
        }

        [[nodiscard]] const CGemsTexturesCache& texturesCache() const {
            return _texturesCache;
        }

        [[nodiscard]] CGemsMaterialsCache& materialsCache() {
            return _materialsCache;
        }

        [[nodiscard]] const CGemsMaterialsCache& materialsCache() const {
            return _materialsCache;
        }

    private:
        const render::vk::CGemsVkContext& _context;
        CGemsModelsCache _modelCache;
        CGemsTexturesCache _texturesCache;
        CGemsMaterialsCache _materialsCache;
    };
}
