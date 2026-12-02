//
// Created by ded on 01.12.2026.
//

#include "ClientAPIBridge.h"

#include <memory>
#include <utility>

#include "ClientAPI/API.h"
#include "ClientAPI/Input/Input_Impl.hpp"
#include "ClientAPI/Cache/Cache.h"
#include "ClientAPI/Cache/Cache_Impl.hpp"
#include "ClientAPI/Entities/Entities_Impl.hpp"
#include "ClientAPI/Scene/Camera/Camera.h"
#include "ClientAPI/Scene/Camera/Camera_Impl.hpp"
#include "ClientCore/Control/KeyMouseInput.h"
#include "ClientCore/Render/Scene/SceneObjects.h"
#include "CommonCore/Utility/Debug.h"

namespace cgems::client::api::bridge {
    CGemsClientAPIBridge::CGemsClientAPIBridge(std::unique_ptr<IClientGame> clientGame) : _clientGameAPI(std::move(clientGame)) {
        DEBUG::ASSERT(this->_clientGameAPI != nullptr, "Tried to get NULL clientGameAPI");
        this->_clientGameAPI->onRegisterHandlers(this->_handlersRegistry);
        this->_preloadRegistry = std::make_unique<assets::CAssetPreloadRegistry>();
    }

    CGemsClientAPIBridge::~CGemsClientAPIBridge() {
        this->_clientGameAPI.reset();
    }

    void CGemsClientAPIBridge::initializeClientInput(client::input::CGemsInput& input) {
        input::CKeyboard keyboard {std::make_unique<input::CKeyboard::Impl>(input.keyboard())};
        input::CMouse mouse {std::make_unique<input::CMouse::Impl>(input.mouse())};

        this->_clientInput = std::unique_ptr<input::CClientInput>{new input::CClientInput{std::move(keyboard), std::move(mouse)}};
        if (auto* handler = this->_handlersRegistry.inputHandler()) {
            handler->initInput(*_clientInput);
        }
    }

    void CGemsClientAPIBridge::initializeCamera(client::camera::CGemsCamera& camera) {
        this->_clientCamera = std::unique_ptr<camera::CCamera>{new camera::CCamera{std::make_unique<camera::CCamera::Impl>(camera)}};
        if (auto* handler = this->_handlersRegistry.renderSceneHandler()) {
            handler->initScene(*_clientCamera);
        }
    }

    void CGemsClientAPIBridge::initializeAssetCache(client::cache::CGemsCacheCollection& cache) {
        this->_assetCache = std::unique_ptr<cache::CAssetCache>{new cache::CAssetCache{std::make_unique<cache::CAssetCache::Impl>(cache)}};
    }

    void CGemsClientAPIBridge::initializeSceneEntitiesCollection(entity::CGemsSceneEntitiesCollection& entities) {
        this->_sceneEntities = std::unique_ptr<entities::CSceneEntitiesCollection>{new entities::CSceneEntitiesCollection{std::make_unique<entities::CSceneEntitiesCollection::Impl>(entities)}};
    }

    void CGemsClientAPIBridge::callPreloadRegistry() const {
        this->_clientGameAPI->onPreloadResources(*this->_preloadRegistry);
    }

    cache::CAssetCache& CGemsClientAPIBridge::getAssetCache() const noexcept {
        return *_assetCache;
    }

    entities::CSceneEntitiesCollection& CGemsClientAPIBridge::getSceneEntities() const noexcept {
        return *_sceneEntities;
    }

    assets::CAssetPreloadRegistry& CGemsClientAPIBridge::getPreloadRegistry() const noexcept {
        return *_preloadRegistry;
    }
}
