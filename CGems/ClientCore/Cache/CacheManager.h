//
// Created by ded on 01.12.2026.
//

#pragma once

#include <string>
#include <vector>

#include "ClientAPI/APIDefs.hpp"
#include "Cache.h"
#include "ClientAPI/Assets/Assets.h"
#include "CommonCore/Utility/IO.h"

namespace cgems::client::cache {
    struct CGemsModelPreloadRequest {
        io::CGemsResourcePath _path;
        std::string _id {};

        explicit CGemsModelPreloadRequest(const cgems::client::api::assets::ModelPreloadRequest& request)
            : _path(static_cast<io::CGemsResourcePath>(request._path)), _id(request._id.value) {}
    };

    struct CGemsTexturePreloadRequest {
        io::CGemsResourcePath _path;
        std::string _id {};

        explicit CGemsTexturePreloadRequest(const cgems::client::api::assets::TexturePreloadRequest& request)
            : _path(static_cast<io::CGemsResourcePath>(request._path)), _id(request._id.value) {}
    };

    class CGemsCacheCollection {
    public:
        explicit CGemsCacheCollection(const vk::CGemsVkContext& context) : _context{context}, _modelCache{context}, _texturesCache{context}, _materialsCache{context} {};
        ~CGemsCacheCollection() = default;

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
        const vk::CGemsVkContext& _context;
        CGemsModelsCache _modelCache;
        CGemsTexturesCache _texturesCache;
        CGemsMaterialsCache _materialsCache;
    };

    class CGemsClientCacheManager {
    public:
        explicit CGemsClientCacheManager(vk::CGemsVkContext& context) : _context{context}, _caches{context} {}
        ~CGemsClientCacheManager() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsClientCacheManager)

        void addModelPreloadRequest(const CGemsModelPreloadRequest& request) {
            this->_modelsPreloadRequests.emplace_back(request);
        }

        void addTexturePreloadRequest(const CGemsTexturePreloadRequest& request) {
            this->_texturesPreloadRequests.emplace_back(request);
        }

        void loadRequestsIntoCache(const vk::CGemsVkQueue& graphicsQueue);

        [[nodiscard]] const CGemsCacheCollection& caches() const {
            return _caches;
        }

        [[nodiscard]] CGemsCacheCollection& caches() {
            return _caches;
        }

    private:
        const vk::CGemsVkContext& _context;
        CGemsCacheCollection _caches;
        std::vector<CGemsModelPreloadRequest> _modelsPreloadRequests;
        std::vector<CGemsTexturePreloadRequest> _texturesPreloadRequests;
    };
}
