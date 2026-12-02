
#pragma once

#include <memory>

#include "ClientAPI/API.h"
#include "ClientAPI/Assets/Assets.h"
#include "ClientAPI/Handlers/Handlers.h"

namespace cgems::test_logic {
    class CTestImGuiRenderHandler final : public client::api::handlers::IImGuiRenderHandler {
    public:
        void onInitImGui() override;

        void initInput(const client::api::input::CClientInput& input);

        void onRenderImGuiFrames() override;

    private:
        const client::api::input::CClientInput* _input{};
    };

    class CTestRenderSceneHandler final : public client::api::handlers::IRenderSceneHandler {
    public:
        void initScene(const client::api::camera::CCamera& camera) override;
        void onInitScene(client::api::entities::CSceneEntitiesCollection& entities) override;
    };

    class CTestInputHandler final : public client::api::handlers::IInputHandler {
    public:
        CTestInputHandler() = default;

        void initInput(const client::api::input::CClientInput& input) override;

        void onUpdateInput(double deltaTime) override;

    private:
        static constexpr float MOUSE_SENSITIVITY = 0.5f;
        static constexpr float MOVEMENT_SPEED = 5.0f;
    };

    class CTestGame final : public client::api::IClientGame {
    public:
        CTestGame();
        ~CTestGame() override;

        CLASS_NO_COPY_NO_MOVE(CTestGame);

        void onRegisterHandlers(client::api::handlers::CHandlersRegistry& registry) override;
        void onPreloadResources(client::api::assets::CAssetPreloadRegistry& preloadRegistry) override;

    private:
        std::unique_ptr<CTestInputHandler> _inputHandler;
        std::unique_ptr<CTestImGuiRenderHandler> _imGuiRenderHandler;
        std::unique_ptr<CTestRenderSceneHandler> _renderSceneHandler;
    };

}
