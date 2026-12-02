/*
* Created by gltex on 22.11.2026.
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "Handlers/Handlers.h"

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge;
}

namespace cgems::client::api {
    namespace assets {
        class CAssetPreloadRegistry;
    }

    class CClientContext;

    struct CClientRuntimeSettings {
        std::string _title;
        uint32_t _windowWidth;
        uint32_t _windowHeight;
    };

    class IClientGame {
    public:
        IClientGame() = default;
        virtual ~IClientGame() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(IClientGame);

        virtual void onRegisterHandlers(handlers::CHandlersRegistry& registry) {}
        virtual void onPreloadResources(assets::CAssetPreloadRegistry& preloadRegistry) {}
    };

    class CClient {
    public:
        explicit CClient(CClientRuntimeSettings&& settings)
            : _settings(std::move(settings)) {}

        ~CClient() = default;

        void run(std::unique_ptr<IClientGame> clientGame);

        CLASS_NO_COPY_NO_MOVEASSIGN(CClient);

    private:
        CClientRuntimeSettings _settings;
    };

}

#define DECLARE_BRIDGE friend class ::cgems::client::api_bridge::CGemsClientRuntimeAPIBridge;
#define DECLARE_BRIDGE_FS namespace cgems::client::api_bridge { class CGemsClientRuntimeAPIBridge; }