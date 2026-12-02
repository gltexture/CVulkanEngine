//
// Created by gltex on 23.11.2026.
//

#pragma once

#include "CommonCore/Utility/System.h"

namespace cgems::client::api::camera {
    class CCamera;
}

namespace cgems::client::api::input {
    class CClientInput;
}

namespace cgems::client::api::entities {
    class CSceneEntitiesCollection;
}

namespace cgems::client::api::handlers {
    class IInputHandler {
    public:
        IInputHandler() = default;
        CLASS_NO_COPY_NO_MOVE(IInputHandler)

        virtual ~IInputHandler() = default;

        virtual void initInput(const input::CClientInput& input);
        virtual void onUpdateInput(double deltaTime) = 0;
    };

    class IImGuiRenderHandler {
    public:
        IImGuiRenderHandler() = default;
        CLASS_NO_COPY_NO_MOVE(IImGuiRenderHandler)

        virtual ~IImGuiRenderHandler() = default;

        virtual void onInitImGui() {}
        virtual void onRenderImGuiFrames() {}
    };

    class IRenderSceneHandler {
    public:
        IRenderSceneHandler() = default;
        CLASS_NO_COPY_NO_MOVE(IRenderSceneHandler)

        virtual ~IRenderSceneHandler() = default;

        virtual void initScene(const camera::CCamera& camera);
        virtual void onInitScene(entities::CSceneEntitiesCollection& collection) {}
    };

    class CHandlersRegistry {
    public:
        CHandlersRegistry() = default;

        CLASS_NO_COPY_NO_MOVE(CHandlersRegistry);

        void registerInputHandler(IInputHandler& handler) noexcept {
            this->_inputHandler = &handler;
        }

        void registerImGuiRenderHandler(IImGuiRenderHandler& handler) noexcept {
            this->_imGuiRenderHandler = &handler;
        }

        void registerRenderSceneHandler(IRenderSceneHandler& handler) noexcept {
            this->_renderSceneHandler = &handler;
        }

        [[nodiscard]] IInputHandler* inputHandler() const noexcept {
            return this->_inputHandler;
        }

        [[nodiscard]] IImGuiRenderHandler* imGuiRenderHandler() const noexcept {
            return this->_imGuiRenderHandler;
        }

        [[nodiscard]] IRenderSceneHandler* renderSceneHandler() const noexcept {
            return this->_renderSceneHandler;
        }

    private:
        IInputHandler* _inputHandler{};
        IImGuiRenderHandler* _imGuiRenderHandler{};
        IRenderSceneHandler* _renderSceneHandler{};
    };
}
