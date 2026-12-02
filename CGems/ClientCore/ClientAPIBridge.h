//
// Created by ded on 01.12.2026.
//
#pragma once

#include <memory>

#include "ClientAPI/Handlers/Handlers.h"
#include "CommonCore/Utility/System.h"
#include "Render/Scene/Camera/Camera.h"

namespace cgems::client::cache {
    class CGemsCacheCollection;
}

namespace cgems::client::entity {
    class CGemsSceneEntitiesCollection;
}

namespace cgems::client::input {
    class CGemsInput;
}

namespace cgems::client::api {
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

    namespace scene {
        class CSceneEntitiesCollection;
    }

    namespace assets {
        class CAssetPreloadRegistry;
    }

    namespace handlers {
        class CHandlersRegistry;
    }
}

namespace cgems::client::api::bridge {
    class CGemsClientAPIBridge {
    public:
        explicit CGemsClientAPIBridge(std::unique_ptr<IClientGame> clientGame);
        ~CGemsClientAPIBridge();

        CLASS_NO_COPY_NO_MOVE(CGemsClientAPIBridge);

        void initializeClientInput(client::input::CGemsInput& input);
        void initializeCamera(client::camera::CGemsCamera& camera);
        void initializeAssetCache(client::cache::CGemsCacheCollection& cache);
        void initializeSceneEntitiesCollection(entity::CGemsSceneEntitiesCollection& entities);

        void callPreloadRegistry() const;

        [[nodiscard]] cache::CAssetCache& getAssetCache() const noexcept;

        [[nodiscard]] entities::CSceneEntitiesCollection& getSceneEntities() const noexcept;

        [[nodiscard]] assets::CAssetPreloadRegistry& getPreloadRegistry() const noexcept;

        [[nodiscard]] IClientGame& clientGameApi() const noexcept {
            return *_clientGameAPI;
        }

        [[nodiscard]] handlers::CHandlersRegistry& getHandlersRegistry() {
            return _handlersRegistry;
        }

    private:
        std::unique_ptr<IClientGame> _clientGameAPI{};

        handlers::CHandlersRegistry _handlersRegistry{};

        std::unique_ptr<camera::CCamera> _clientCamera{};
        std::unique_ptr<input::CClientInput> _clientInput{};

        std::unique_ptr<cache::CAssetCache> _assetCache{};
        std::unique_ptr<entities::CSceneEntitiesCollection> _sceneEntities{};
        std::unique_ptr<assets::CAssetPreloadRegistry> _preloadRegistry{};
    };
}

namespace cgems::client {
    namespace api::bridge {
        class CGemsClientAPIBridge;
    }

    extern std::unique_ptr<api::bridge::CGemsClientAPIBridge> ApiBridge;
}