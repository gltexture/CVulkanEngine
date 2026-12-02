//
// Created by ded on 01.12.2026.
//
#pragma once

#include <memory>

#include "ClientAPI/Handlers/Handlers.h"
#include "CommonCore/Utility/System.h"
#include "Render/Scene/Camera/Camera.h"

namespace cgems::client {
    namespace api {
        namespace camera {
            class CCamera;
        }

        class IClientGame;

        namespace input {
            class CClientInput;
        }

        namespace cache {
            class CAssetCache;
        }

        namespace entities {
            class CSceneEntitiesCollection;
        }

        namespace assets {
            class CAssetPreloadRegistry;
        }
    }

    namespace input {
        class CGemsInput;
    }

    namespace cache::manager {
        class CGemsCacheCollection;
    }

    namespace render::entity {
        class CGemsSceneEntitiesCollection;
    }
}

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge {
    public:
        explicit CGemsClientRuntimeAPIBridge(std::unique_ptr<api::IClientGame> clientGame);
        ~CGemsClientRuntimeAPIBridge();

        CLASS_NO_COPY_NO_MOVE(CGemsClientRuntimeAPIBridge);

        void initializeClientInput(input::CGemsInput& input);
        void initializeCamera(render::camera::CGemsCamera& camera);
        void initializeAssetCache(cache::manager::CGemsCacheCollection& cache);
        void initializeSceneEntitiesCollection(render::entity::CGemsSceneEntitiesCollection& entities);

        void callPreloadRegistry() const;

        [[nodiscard]] api::cache::CAssetCache& getAssetCache() const noexcept;

        [[nodiscard]] api::entities::CSceneEntitiesCollection& getSceneEntities() const noexcept;

        [[nodiscard]] api::assets::CAssetPreloadRegistry& getPreloadRegistry() const noexcept;

        [[nodiscard]] api::IClientGame& clientGameApi() const noexcept {
            return *_clientGameAPI;
        }


        [[nodiscard]] api::handlers::CHandlersRegistry& getHandlersRegistry() {
            return _handlersRegistry;
        }

    private:
        std::unique_ptr<api::IClientGame> _clientGameAPI{};

        api::handlers::CHandlersRegistry _handlersRegistry{};

        std::unique_ptr<api::camera::CCamera> _clientCamera{};
        std::unique_ptr<api::input::CClientInput> _clientInput{};

        std::unique_ptr<api::cache::CAssetCache> _assetCache{};
        std::unique_ptr<api::entities::CSceneEntitiesCollection> _sceneEntities{};
        std::unique_ptr<api::assets::CAssetPreloadRegistry> _preloadRegistry{};
    };
}

namespace cgems::client {
    inline std::unique_ptr<api_bridge::CGemsClientRuntimeAPIBridge> ApiBridge{};
}