/*
* Created by gltex on 22.11.2026.
 */

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "APIDefs.hpp"
#include "Handlers/Handlers.h"

DECLARE_BRIDGE_FORWARD_STRUCTURE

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