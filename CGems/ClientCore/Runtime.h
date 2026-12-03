#pragma once

#include <memory>

#include "ClientAPI/API.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client {
    namespace vk {
        class CGemsVkContext;
    }

    namespace input {
        class CGemsInput;
    }

    namespace render {
        class CGemsRenderLoop;
    }

    namespace window {
        class CGemsGlfwWindow;
    }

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

    struct CGemsRuntimeContext {
        input::CGemsInput& _input;
        window::CGemsGlfwWindow& _window;
        double _deltaTime{};
        double _totalTime{};
    };

    class CGemsClientRuntime {
    public:
        explicit CGemsClientRuntime(std::unique_ptr<api::IClientGame> clientGame, api::CClientRuntimeSettings data);
        ~CGemsClientRuntime();

        CLASS_NO_COPY_NO_MOVE(CGemsClientRuntime)

        void runClientLoop() const;

    private:
        const api::CClientRuntimeSettings _engineData;
        std::unique_ptr<input::CGemsInput> _input;
        std::unique_ptr<window::CGemsGlfwWindow> _glfwWindow;
        std::unique_ptr<vk::CGemsVkContext> _vkContext;
        std::unique_ptr<render::CGemsRenderLoop> _renderLoop;
        bool _initialized = false;
    };
}
