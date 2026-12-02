#include "ClientCore/Runtime.h"

#include <memory>
#include <utility>

#include "ClientAPIBridge.h"
#include "Control/KeyMouseInput.h"
#include "Render/GLFW/GLFWWindow.h"
#include "Render/Vulkan/RenderCore.h"

namespace cgems::client {
    CGemsClientRuntime::CGemsClientRuntime(std::unique_ptr<api::IClientGame> clientGame, api::CClientRuntimeSettings data)
        : _engineData(std::move(data)) {
        ApiBridge = std::make_unique<api_bridge::CGemsClientRuntimeAPIBridge>(std::move(clientGame));
        window::createWindow(this->_engineData);
        input::setupInput(*window::GlfwWindow);
        {
            ApiBridge->initializeClientInput(*input::ClientInput);
        }
        render::vk::createRenderCore(*window::GlfwWindow);
        this->runClientLoop();
        this->_initialized = true;
    }

    CGemsClientRuntime::~CGemsClientRuntime() {
        if (!this->_initialized) {
            return;
        }
        render::vk::cleanRenderCore();
        input::destroyInput();
        window::destroyWindow();
        {
            ApiBridge.reset();
        }
        this->_initialized = false;
    }

    // TODO render and input ownership
    void CGemsClientRuntime::runClientLoop() {
        while (!window::GlfwWindow->shouldBeClosed()) {
            static double LastTime = glfwGetTime();
            const double Time = glfwGetTime();
            const double DeltaTime = Time - LastTime;
            LastTime = Time;
            input::updateInput(DeltaTime);
            render::vk::tickRender(DeltaTime);
        }
    }
}