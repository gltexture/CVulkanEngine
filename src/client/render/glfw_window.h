#pragma once

#include <memory>

#include "client/api/client_api.h"
#include "GLFW/glfw3.h"
#include "glm/vec2.hpp"
#include "core/utility/system.h"

namespace cgems::client::window {
    class CGemsGlfwWindow {
    public:
        explicit CGemsGlfwWindow(const api::CClientRuntimeSettings& engineData);

        ~CGemsGlfwWindow();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsGlfwWindow);

        void closeWindow() const;

        [[nodiscard]] bool shouldBeClosed() const;

        [[nodiscard]] GLFWwindow* glfwWindowDescriptor() const {
            return _glfwWindowDescriptor;
        }

        [[nodiscard]] glm::uvec2 size() const {
            int width = 0;
            int height = 0;
            glfwGetWindowSize(_glfwWindowDescriptor, &width, &height);
            return {width, height};
        }

    private:
        GLFWwindow* _glfwWindowDescriptor;
        glm::uvec2 glfwWindowSize{};
    };

    extern std::unique_ptr<CGemsGlfwWindow> GlfwWindow;

    void createWindow(const api::CClientRuntimeSettings& engineData);

    void destroyWindow();
}
