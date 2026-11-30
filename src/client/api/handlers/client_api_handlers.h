//
// Created by gltex on 23.11.2026.
//

#pragma once
#include "client/api/client_api_context.h"
#include "client/api/entities/client_api_entities.h"
#include "core/utility/system.h"

namespace cgems::client::api::input {
    class CClientInput;
}

namespace cgems::client::api::handlers {
    class IInputHandler {
    public:
        virtual ~IInputHandler() = default;

        CLASS_NO_COPY_NO_MOVE(IInputHandler)

        virtual void onUpdateInput(const input::CClientInput& input, double deltaTime);
    };

    class IImGuiRenderHandler {
    public:
        virtual ~IImGuiRenderHandler() = default;

        CLASS_NO_COPY_NO_MOVE(IImGuiRenderHandler)

        virtual void onInitImGui() {}
        virtual void onRenderImGuiFrames(CClientContext& clientContext) {}
    };

    class IRenderSceneHandler {
    public:
        virtual ~IRenderSceneHandler() = default;

        CLASS_NO_COPY_NO_MOVE(IRenderSceneHandler)

        virtual void onInitScene(entities::CSceneEntitiesCollection& collection) {}
    };
}
