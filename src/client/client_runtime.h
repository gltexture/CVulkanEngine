#pragma once

#include "core/utility/system.h"

namespace cgems::client {
    class CGemsClientRuntime {
    public:
        explicit CGemsClientRuntime(std::unique_ptr<api::IClientGame> clientGame, api::CClientRuntimeSettings data);
        ~CGemsClientRuntime();

        CLASS_NO_COPY_NO_MOVE(CGemsClientRuntime)

        void run();

    private:
        const api::CClientRuntimeSettings _engineData;
        bool _initialized = false;
    };

    namespace api_bridge {
        class CGemsClientRuntimeAPIBridge {
        public:
            explicit CGemsClientRuntimeAPIBridge(std::unique_ptr<api::IClientGame> clientGame) : _clientGameAPI(std::move(clientGame)) {}
            ~CGemsClientRuntimeAPIBridge();

            CLASS_NO_COPY_NO_MOVE(CGemsClientRuntimeAPIBridge);

            void initializeClientInput(input::CGemsInput& input);
            void initializeAssetCache(cache::CGemsCacheCollection& cache);
            void initializeSceneEntitiesCollection(render::entity::CGemsSceneEntitiesCollection& entities);
            void initializePreloadRegistry();

            void loadPreloadRegistryIntoCache(cache::CGemsCacheCollection &caches);

            [[nodiscard]] api::CClientContext& clientContext() noexcept;
            [[nodiscard]] api::cache::CAssetCache& assetCache() noexcept;
            [[nodiscard]] api::entities::CSceneEntitiesCollection& sceneEntities() noexcept;
            [[nodiscard]] api::assets::CAssetPreloadRegistry& preloadRegistry() noexcept;

        private:
            std::unique_ptr<api::IClientGame> _clientGameAPI;
            std::unique_ptr<api::input::CClientInput> _clientInput;
            std::unique_ptr<api::CClientContext> _clientContext;

            std::unique_ptr<api::cache::CAssetCache> _assetCache;
            std::unique_ptr<api::entities::CSceneEntitiesCollection> _sceneEntities;
            std::unique_ptr<api::assets::CAssetPreloadRegistry> _preloadRegistry;
        };
    }

    inline std::unique_ptr<api_bridge::CGemsClientRuntimeAPIBridge> ApiBridge {};
}
