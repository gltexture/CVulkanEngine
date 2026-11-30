//
// Created by gltex on 25.11.2026.
//

#include "client_api_cache.h"

#include "client_api_cache__impl.hpp"
#include "client/api/assets/client_api_assets.h"
#include "client/cache/client_cache.h"

namespace cgems::client::api::cache {
    CAssetCache::~CAssetCache() = default;

    assets::ModelId CAssetCache::loadModel(const io::CResourcePath& path) {
    }


    assets::TextureId CAssetCache::loadTexture(const io::CResourcePath& path) {
    }

    bool CAssetCache::contains(const assets::ModelId& id) const {
        return _impl->_cacheCollection.modelsCache().getModel(id.value) != nullptr;
    }

    bool CAssetCache::contains(const assets::TextureId& id) const {
        return _impl->_cacheCollection.texturesCache().getTexture(id.value);
    }


    bool CAssetCache::contains(const assets::MaterialId& id) const {
        return _impl->_cacheCollection.materialsCache().getMaterial(id.value) != nullptr;
    }

    CAssetCache::CAssetCache(std::unique_ptr<Impl> impl)
        : _impl{std::move(impl)} {}
}
