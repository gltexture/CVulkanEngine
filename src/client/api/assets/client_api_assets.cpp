//
// Created by gltex on 24.11.2026.
//

#include "client_api_assets.h"
#include "client/cache/client_cache.h"
#include "client_api_assets__impl.hpp"

namespace cgems::client::api::assets {
    CAssetPreloadRegistry::CAssetPreloadRegistry()
        : _impl{std::make_unique<Impl>()} {
    }

    CAssetPreloadRegistry::~CAssetPreloadRegistry() = default;

    ModelId CAssetPreloadRegistry::preloadModel(const ModelPreloadRequest& request) const {
        const ModelId id = {request._id.value.empty() ? request._path.path().string() : request._id.value};
        this->_impl->_modelRequests.push_back({
            ._path = request._path,
            ._id = id
        });
        return id;
    }

    TextureId CAssetPreloadRegistry::preloadTexture(const TexturePreloadRequest& request) const {
        const TextureId id = {request._id.value.empty() ? request._path.path().string() : request._id.value};
        this->_impl->_textureRequests.push_back({
            ._path = request._path,
            ._id = id
        });
        return id;
    }
}