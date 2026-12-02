#include "GLFWWindow.h"

#include <utility>

#include "CommonCore/Utility/Exceptions.h"
#include "ClientCore/Runtime.h"

namespace cgems::client::window {
    std::unique_ptr<CGemsGlfwWindow> GlfwWindow;

    CGemsGlfwWindow::CGemsGlfwWindow(const api::CClientRuntimeSettings& engineData) {
        if (!glfwInit()) {
            throw exc::CGemsException("Failed to initialize GLFW");
        }

        if (!glfwVulkanSupported()) {
            throw exc::CGemsException("Vulkan is not supported by GLFW on this system");
        }

        if (const GLFWvidmode* videoMode = glfwGetVideoMode(glfwGetPrimaryMonitor()); videoMode == nullptr) {
            throw exc::CGemsException("Failed to get GLFW video mode");
        }

        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_MAXIMIZED, GLFW_FALSE);

        this->_glfwWindowDescriptor = glfwCreateWindow(static_cast<int>(engineData._windowWidth), static_cast<int>(engineData._windowHeight), engineData._title.c_str(), nullptr, nullptr);
        if (this->_glfwWindowDescriptor == nullptr) {
            throw exc::CGemsException("Failed to create GLFW window");
        }
    }

    CGemsGlfwWindow::~CGemsGlfwWindow() {
        if (this->_glfwWindowDescriptor != nullptr) {
            glfwDestroyWindow(this->_glfwWindowDescriptor);
            this->_glfwWindowDescriptor = nullptr;
        }
        glfwTerminate();
    }

    void CGemsGlfwWindow::closeWindow() const {
        glfwSetWindowShouldClose(this->_glfwWindowDescriptor, GLFW_TRUE);
    }

    bool CGemsGlfwWindow::shouldBeClosed() const {
        return glfwWindowShouldClose(this->_glfwWindowDescriptor) == GLFW_TRUE;
    }

    void createWindow(const api::CClientRuntimeSettings& engineData) {
        GlfwWindow = std::make_unique<CGemsGlfwWindow>(engineData);
    }

    void destroyWindow() {
        if (GlfwWindow != nullptr) {
            GlfwWindow.reset();
        }
    }
}
