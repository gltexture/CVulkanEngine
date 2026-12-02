
#include "TestGame.h"

#include <numbers>

#include <GLFW/glfw3.h>
#include <glm/gtx/quaternion.hpp>
#include <imgui.h>

#include "ClientAPI/Input/Input.h"
#include "ClientAPI/Scene/Camera/Camera.h"
#include "ClientAPI/Entities/Entities.h"
#include "ClientAPI/Assets/Assets.h"
#include "ClientAPI/Utility/IO.h"

namespace cgems::test_logic {
    static const client::api::input::CClientInput* _input;
    static const client::api::camera::CCamera* _camera;
    static client::api::assets::ModelId _modelId;

    CTestGame::CTestGame() : _inputHandler{std::make_unique<CTestInputHandler>()},_imGuiRenderHandler{std::make_unique<CTestImGuiRenderHandler>()},_renderSceneHandler{std::make_unique<CTestRenderSceneHandler>()} {}

    CTestGame::~CTestGame() = default;

    void CTestGame::onRegisterHandlers(client::api::handlers::CHandlersRegistry& registry) {
        registry.registerInputHandler(*_inputHandler);
        registry.registerImGuiRenderHandler(*_imGuiRenderHandler);
        registry.registerRenderSceneHandler(*_renderSceneHandler);
    }

    void CTestGame::onPreloadResources(client::api::assets::CAssetPreloadRegistry& preloadRegistry) {
        _modelId = preloadRegistry.preloadModel({
            ._path = client::api::io::CResourcePath{
                "limbo_final/limbo.gltf"
            },
            ._id = {}
        });
    }

    void CTestInputHandler::initInput(const client::api::input::CClientInput& input) {
        _input = &input;
    }

    void CTestInputHandler::onUpdateInput(const double deltaTime) {
        if (_input == nullptr || _camera == nullptr) {
            return;
        }

        const auto& keyboard = _input->keyboard();
        auto& camera = const_cast<client::api::camera::CCamera&>(*_camera);

        const float move = static_cast<float>(deltaTime) * MOVEMENT_SPEED;

        if (keyboard.isDown(GLFW_KEY_W)) {
            camera.moveForward(move);
        } else if (keyboard.isDown(GLFW_KEY_S)) {
            camera.moveBackwards(move);
        }

        if (keyboard.isDown(GLFW_KEY_A)) {
            camera.moveLeft(move);
        } else if (keyboard.isDown(GLFW_KEY_D)) {
            camera.moveRight(move);
        }

        if (keyboard.isDown(GLFW_KEY_SPACE)) {
            camera.moveUp(move);
        } else if (keyboard.isDown(GLFW_KEY_LEFT_SHIFT)) {
            camera.moveDown(move);
        }

        constexpr float rotation = static_cast<float>(
            std::numbers::pi / 180.0 * MOUSE_SENSITIVITY
        );

        if (keyboard.isDown(GLFW_KEY_UP)) {
            camera.addRotation(-rotation, 0.0f);
        } else if (keyboard.isDown(GLFW_KEY_DOWN)) {
            camera.addRotation(rotation, 0.0f);
        }

        if (keyboard.isDown(GLFW_KEY_LEFT)) {
            camera.addRotation(0.0f, -rotation);
        } else if (keyboard.isDown(GLFW_KEY_RIGHT)) {
            camera.addRotation(0.0f, rotation);
        }
    }

    void CTestRenderSceneHandler::initScene(const client::api::camera::CCamera& camera) {
        _camera = &camera;
    }

    void CTestRenderSceneHandler::onInitScene(client::api::entities::CSceneEntitiesCollection& entities) {
        client::api::entities::CSceneEntity entity = entities.addEntity("CubeEnt", _modelId);
        auto& transform = entity.transform();

        transform.setPosition({0.0f, 0.0f, -6.0f});

        transform.setRotation(glm::angleAxis(
            glm::radians(0.0f),
            glm::vec3{1.0f, 1.0f, 1.0f}
        ));
    }

    void CTestImGuiRenderHandler::initInput(const client::api::input::CClientInput& input) {
        _input = &input;
    }

    void CTestImGuiRenderHandler::onInitImGui() {
    }

    void CTestImGuiRenderHandler::onRenderImGuiFrames() {
        if (_input == nullptr) {
            return;
        }

        ImGuiIO& io = ImGui::GetIO();

        const auto& mouse = _input->mouse();
        const auto position = mouse.position();

        io.AddMousePosEvent(position.x, position.y);

        io.AddMouseButtonEvent(0, mouse.isDown(0));
        io.AddMouseButtonEvent(1, mouse.isDown(1));
        io.AddMouseButtonEvent(2, mouse.isDown(2));
    }

}
