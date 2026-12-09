//
// Created by gltex on 22.11.2026.
//

#pragma once

#include "CommonCore/Utility/System.h"

namespace cgems::server::api {
    struct CServerRuntimeSettings {
        std::string _title;
    };

    class IServerGame {
    public:
        IServerGame() = default;
        virtual ~IServerGame() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(IServerGame);

        //virtual void onRegisterHandlers(handlers::CHandlersRegistry& registry) {}
        //virtual void onPreloadResources(assets::CAssetPreloadRegistry& preloadRegistry) {}
    };

    class CServer {
    public:
        explicit CServer(CServerRuntimeSettings&& settings)
            : _settings(std::move(settings)) {}

        ~CServer() = default;

        void run(std::unique_ptr<IServerGame> serverGame);

        CLASS_NO_COPY_NO_MOVEASSIGN(CServer);

    private:
        CServerRuntimeSettings _settings;
    };
}
