//
// Created by gltex on 22.11.2026.
//

#pragma once
#include <utility>
#include "client/render/scene/vulkan_render_scene__deferred.h"
#include "client/render/scene/vulkan_render_scene__imgui.h"
#include "client/render/scene/vulkan_scene_objects.h"
#include "handlers/client_api_handlers.h"

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge;
}

namespace cgems::client::api {
    class CClientContext;

    struct CClientRuntimeSettings {
        std::string _title;
        uint32_t _windowWidth;
        uint32_t _windowHeight;
    };

    class IClientGame {
    public:
        virtual ~IClientGame() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(IClientGame);

        virtual void onInit(CClientContext& context) = 0;
        virtual void onShutdown() = 0;

        [[nodiscard]]
        virtual std::unique_ptr<handlers::IInputHandler> createInputHandler() {
            return nullptr;
        }

        [[nodiscard]]
        virtual std::unique_ptr<handlers::IImGuiRenderHandler> createImGuiRenderHandler() {
            return nullptr;
        }

        [[nodiscard]]
        virtual std::unique_ptr<handlers::IRenderSceneHandler> createRenderSceneHandler() {
            return nullptr;
        }
    };

    class CClient {
    public:
        explicit CClient(CClientRuntimeSettings&& settings) : _settings(std::move(settings)) {}
        ~CClient() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(CClient);

        void run(std::unique_ptr<IClientGame> clientGame);

    private:
        CClientRuntimeSettings _settings;
    };
}

#define DECLARE_BRIDGE friend class cgems::client::api_bridge::CGemsClientRuntimeAPIBridge;
#define DECLARE_BRIDGE_FS \
namespace cgems::client::api_bridge { \
class CGemsClientRuntimeAPIBridge; \
}
