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

namespace cgems::client::api_bridge {
    CGemsClientRuntimeAPIBridge::CGemsClientRuntimeAPIBridge(std::unique_ptr<api::IClientGame> clientGame) : _clientGameAPI(std::move(clientGame)) {
        DEBUG::ASSERT(this->_clientGameAPI != nullptr, "Tried to get NULL clientGameAPI");
        this->_clientGameAPI->onRegisterHandlers(this->_handlersRegistry);
        this->_preloadRegistry = std::make_unique<api::assets::CAssetPreloadRegistry>();
    }

    CGemsClientRuntimeAPIBridge::~CGemsClientRuntimeAPIBridge() {
        this->_clientGameAPI.reset();
    }

    void CGemsClientRuntimeAPIBridge::initializeClientInput(input::CGemsInput& input) {
        api::input::CKeyboard keyboard {std::make_unique<api::input::CKeyboard::Impl>(input.keyboard())};
        api::input::CMouse mouse {std::make_unique<api::input::CMouse::Impl>(input.mouse())};

        this->_clientInput = std::unique_ptr<api::input::CClientInput>{new api::input::CClientInput{std::move(keyboard), std::move(mouse)}};
        if (auto* handler = this->_handlersRegistry.inputHandler()) {
            handler->initInput(*_clientInput);
        }
    }

    void CGemsClientRuntimeAPIBridge::initializeCamera(render::camera::CGemsCamera& camera) {
        this->_clientCamera = std::unique_ptr<api::camera::CCamera>{new api::camera::CCamera{std::make_unique<api::camera::CCamera::Impl>(camera)}};
        if (auto* handler = this->_handlersRegistry.renderSceneHandler()) {
            handler->initScene(*_clientCamera);
        }
    }

    void CGemsClientRuntimeAPIBridge::initializeAssetCache(cache::manager::CGemsCacheCollection& cache) {
        this->_assetCache = std::unique_ptr<api::cache::CAssetCache>{new api::cache::CAssetCache{std::make_unique<api::cache::CAssetCache::Impl>(cache)}};
    }

    void CGemsClientRuntimeAPIBridge::initializeSceneEntitiesCollection(render::entity::CGemsSceneEntitiesCollection& entities) {
        this->_sceneEntities = std::unique_ptr<api::entities::CSceneEntitiesCollection>{new api::entities::CSceneEntitiesCollection{std::make_unique<api::entities::CSceneEntitiesCollection::Impl>(entities)}};
    }

    void CGemsClientRuntimeAPIBridge::callPreloadRegistry() const {
        this->_clientGameAPI->onPreloadResources(*this->_preloadRegistry);
    }

    api::cache::CAssetCache& CGemsClientRuntimeAPIBridge::getAssetCache() const noexcept {
        return *_assetCache;
    }

    api::entities::CSceneEntitiesCollection& CGemsClientRuntimeAPIBridge::getSceneEntities() const noexcept {
        return *_sceneEntities;
    }

    api::assets::CAssetPreloadRegistry& CGemsClientRuntimeAPIBridge::getPreloadRegistry() const noexcept {
        return *_preloadRegistry;
    }
}
