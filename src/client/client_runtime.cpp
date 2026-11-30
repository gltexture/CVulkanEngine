#include "render/glfw_window.h"
#include "control/client_input.h"
#include "render/vulkan_render_core.h"
#include "client_runtime.h"
#include <utility>

#include "api/assets/client_api_assets__impl.hpp"
#include "api/cache/client_api_cache__impl.hpp"
#include "api/input/client_api_input__impl.hpp"

namespace cgems::client {
    CGemsClientRuntime::CGemsClientRuntime(std::unique_ptr<api::IClientGame> clientGame, api::CClientRuntimeSettings data)
        : _engineData(std::move(data)) {
        ApiBridge = std::make_unique<api_bridge::CGemsClientRuntimeAPIBridge>(std::move(clientGame));
        window::createWindow(this->_engineData);
        input::setupInput(*window::GlfwWindow);
        {
            ApiBridge->initializeClientInput(*input::ClientInput);
        }
        render::vk::createRenderCore(*window::GlfwWindow);
        {
            ApiBridge->initializePreloadRegistry();
        }
        this->run();

        this->_initialized = true;
    }

    CGemsClientRuntime::~CGemsClientRuntime() {
        if (!this->_initialized) {
            return;
        }
        render::vk::cleanRenderCore();
        input::destroyInput();
        window::destroyWindow();
        {
            ApiBridge.reset();
        }
        this->_initialized = false;
    }

    void CGemsClientRuntime::run() {
        while (!window::GlfwWindow->shouldBeClosed()) {
            input::updateInput();
            render::vk::runRender();
        }
    }
}

namespace cgems::client::api_bridge {
    CGemsClientRuntimeAPIBridge::~CGemsClientRuntimeAPIBridge() = default;

    void CGemsClientRuntimeAPIBridge::initializeClientInput(input::CGemsInput& input) {
        api::input::CKeyboard keyboard{std::make_unique<api::input::CKeyboard::Impl>(input.keyboard())};
        api::input::CMouse mouse{std::make_unique<api::input::CMouse::Impl>(input.mouse())};

        this->_clientInput = std::make_unique<api::input::CClientInput>(std::move(keyboard), std::move(mouse));
        this->_clientContext = std::make_unique<api::CClientContext>(*_clientInput);
    }

    void CGemsClientRuntimeAPIBridge::initializeAssetCache(cache::CGemsCacheCollection& cache) {
        this->_assetCache = std::make_unique<api::cache::CAssetCache>(std::make_unique<api::cache::CAssetCache::Impl>(cache));
    }

    void CGemsClientRuntimeAPIBridge::initializeSceneEntitiesCollection(render::entity::CGemsSceneEntitiesCollection& entities) {
        this->_sceneEntities = std::make_unique<api::entities::CSceneEntitiesCollection>(entities);
    }

    void CGemsClientRuntimeAPIBridge::initializePreloadRegistry() {
        this->_preloadRegistry = std::make_unique<api::assets::CAssetPreloadRegistry>();
    }

    void CGemsClientRuntimeAPIBridge::loadPreloadRegistryIntoCache(cache::CGemsCacheCollection& caches) {
        for (const auto& [_path, _id] : this->_preloadRegistry->_impl->_textureRequests) {
            caches.texturesCache().loadTexture(_id.value, _path.path(), VK_FORMAT_R8G8B8A8_SRGB, true);
        }

        for (const auto& [_path, _id] : this->_preloadRegistry->_impl->_modelRequests) {
            caches.modelsCache().loadModels();
        }
    }

    api::CClientContext& CGemsClientRuntimeAPIBridge::clientContext() noexcept {
        return *_clientContext;
    }

    api::cache::CAssetCache& CGemsClientRuntimeAPIBridge::assetCache() noexcept {
        return *_assetCache;
    }

    api::entities::CSceneEntitiesCollection& CGemsClientRuntimeAPIBridge::sceneEntities() noexcept {
        return *_sceneEntities;
    }

    api::assets::CAssetPreloadRegistry& CGemsClientRuntimeAPIBridge::preloadRegistry() noexcept {
        return *_preloadRegistry;
    }
}
