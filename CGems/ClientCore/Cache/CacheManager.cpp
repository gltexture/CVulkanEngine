//
// Created by ded on 01.12.2026.
//

#include "CacheManager.h"

#include "ClientCore/Render/Assets/Models.h"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "CommonCore/Utility/Logging.inl"

namespace cgems::client::cache {
    void CGemsClientCacheManager::loadRequestsIntoCache(const vk::CGemsVkQueue& graphicsQueue) {
        std::vector<asset::modelLoad::CGemsAssetLoadedModelData> modelsToLoad {};
        modelsToLoad.reserve(this->_modelsPreloadRequests.size());
        for (const auto& t : this->_modelsPreloadRequests) {
            modelsToLoad.push_back(asset::modelLoad::loadModelWithMaterials(t._path));
        }
        std::vector<asset::modelGen::CGemsAssetMaterialData> materials{};
        std::vector<asset::modelGen::CGemsAssetModelData> models{};
        for (const auto& [_modelData, _materialsData]: modelsToLoad) {
            materials.insert(materials.end(), _materialsData.begin(), _materialsData.end());
            models.push_back(_modelData);
        }
        {
            const vk::CGemsVkCommandPool tempPool{this->_context, graphicsQueue.queueFamilyIndex(), true};
            log::info("Loading {} material(s) into cache", materials.size());
            this->_caches.materialsCache().loadMaterials(materials, this->_caches.texturesCache(), tempPool, graphicsQueue);
            log::info("Loaded {} material(s) into cache", materials.size());

            log::info("Transitioning textures into cache");
            this->_caches.texturesCache().transitTextures(tempPool, graphicsQueue);
            log::info("Textures transitioned into cache");

            log::info("Loading {} model(s) into cache", models.size());
            this->_caches.modelsCache().loadModels(models, tempPool, graphicsQueue);
            log::info("Loaded {} model(s) into cache", models.size());
        }
        {
            for (const auto& [_path, _id] : this->_texturesPreloadRequests) {
                this->_caches.texturesCache().loadTexture(_id, _path.path(), VK_FORMAT_R8G8B8A8_SRGB, true);
            }
        }
        {
            this->_modelsPreloadRequests.clear();
            this->_texturesPreloadRequests.clear();
        }
    }
}
