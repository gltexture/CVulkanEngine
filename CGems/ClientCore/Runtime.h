#pragma once

#include <memory>

#include "ClientAPI/APIDefs.hpp"
#include "ClientAPI/API.h"

namespace cgems::client {
    namespace api {
        class IClientGame;
        class CClientContext;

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

    class CGemsClientRuntime {
    public:
        explicit CGemsClientRuntime(std::unique_ptr<api::IClientGame> clientGame, cgems::client::api::CClientRuntimeSettings data);
        ~CGemsClientRuntime();

        CLASS_NO_COPY_NO_MOVE(CGemsClientRuntime)

        void runClientLoop();

    private:
        const cgems::client::api::CClientRuntimeSettings _engineData;
        bool _initialized = false;
    };
}
