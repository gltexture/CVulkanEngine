#include "KeyMouseInput.h"

#include <stdexcept>
#include <unordered_map>
#include <utility>

#include "ClientCore/Runtime.h"
#include "ClientCore/Render/GLFW/GLFWWindow.h"
#include "ClientAPI/Input/Input.h"
#include "ClientCore/ClientAPIBridge.h"

namespace cgems::client::input {
    namespace {
        std::unordered_map<GLFWwindow*, CGemsGlfwInputAdapter*> InputAdapters;
    }

    void CGemsMouse::update(double deltaTime) {
        for (auto& state : this->_buttonStates) {
            state._justPressed = false;
            state._justReleased = false;
        }
        while (!this->_eventQueue.empty()) {
            const auto [button, action] = this->_eventQueue.front();
            this->_eventQueue.pop();
            if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) {
                continue;
            }
            auto& [_down, _justPressed, _justReleased] = this->_buttonStates.at(button);
            if (action == GLFW_PRESS) {
                if (!_down) {
                    _down = true;
                    _justPressed = true;
                }
            } else if (action == GLFW_RELEASE) {
                if (_down) {
                    _down = false;
                    _justReleased = true;
                }
            }
        }
        this->_deltaPosition = {};
        if (this->_previousPosition.x >= 0 && this->_previousPosition.y >= 0 && this->_insideWindow) {
            this->_deltaPosition = this->_currentPosition - this->_previousPosition;
        }
        this->_previousPosition = this->_currentPosition;
    }

    void CGemsMouse::registerButtonCallback(int button, ButtonCallback callback) {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) {
            return;
        }
        if (callback) {
            this->_buttonCallbacks.emplace(button, std::move(callback));
        }
    }

    void CGemsMouse::registerUniversalButtonCallback(ButtonCallback callback) {
        if (callback) {
            this->_universalButtonCallbacks.push_back(std::move(callback));
        }
    }

    void CGemsMouse::registerScrollCallback(ScrollCallback callback) {
        if (callback) {
            this->_scrollCallbacks.push_back(std::move(callback));
        }
    }

    bool CGemsMouse::isDown(const int button) const {
        return button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST && this->_buttonStates[button]._down;
    }

    bool CGemsMouse::isButtonJustPressed(const int button) const {
        return button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST && this->_buttonStates[button]._justPressed;
    }

    bool CGemsMouse::isButtonJustReleased(const int button) const {
        return button >= 0 && button <= GLFW_MOUSE_BUTTON_LAST && this->_buttonStates[button]._justReleased;
    }

    void CGemsKeyboard::update(double deltaTime) {
        for (auto& state : this->_states) {
            state._justPressed = false;
            state._justReleased = false;
        }
        while (!this->_eventQueue.empty()) {
            const auto [key, action] = this->_eventQueue.front();
            this->_eventQueue.pop();
            if (key < 0 || key > GLFW_KEY_LAST) {
                continue;
            }
            auto& [_down, _justPressed, _justReleased] = this->_states.at(key);
            if (action == GLFW_PRESS) {
                if (!_down) {
                    _down = true;
                    _justPressed = true;
                }
            } else if (action == GLFW_RELEASE) {
                if (_down) {
                    _down = false;
                    _justReleased = true;
                }
            }
        }
    }

    void CGemsKeyboard::registerKeyCallback(int key, KeyCallback callback) {
        if (key < 0 || key > GLFW_KEY_LAST) {
            return;
        }
        if (callback) {
            this->_keyCallbacks.emplace(key, std::move(callback));
        }
    }

    void CGemsKeyboard::registerUniversalKeyCallback(KeyCallback callback) {
        if (callback) {
            this->_universalKeyCallbacks.push_back(std::move(callback));
        }
    }

    void CGemsKeyboard::registerCharCallback(const CharCallback& callback) {
        this->_charCallbacks.push_back(callback);
    }

    bool CGemsKeyboard::isDown(const int key) const {
        return key >= 0 && key <= GLFW_KEY_LAST && this->_states[key]._down;
    }

    bool CGemsKeyboard::isJustPressed(const int key) const {
        return key >= 0 && key <= GLFW_KEY_LAST && this->_states[key]._justPressed;
    }

    bool CGemsKeyboard::isJustReleased(const int key) const {
        return key >= 0 && key <= GLFW_KEY_LAST && this->_states[key]._justReleased;
    }

    CGemsGlfwInputAdapter::CGemsGlfwInputAdapter(GLFWwindow* window, CGemsInput& input) : _window(window), _input(input) {
        if (_window == nullptr) {
            throw std::invalid_argument("CGemsGlfwInputAdapter: GLFWwindow is null");
        }

        if (InputAdapters.contains(_window)) {
            throw std::runtime_error("CGemsGlfwInputAdapter: window already has an input adapter");
        }

        InputAdapters.emplace(_window, this);

        this->_previousKeyCallback = glfwSetKeyCallback(_window, &CGemsGlfwInputAdapter::keyCallback);
        this->_previousMouseButtonCallback = glfwSetMouseButtonCallback(_window, &CGemsGlfwInputAdapter::mouseButtonCallback);
        this->_previousScrollCallback = glfwSetScrollCallback(_window, &CGemsGlfwInputAdapter::scrollCallback);
        this->_previousCursorPosCallback = glfwSetCursorPosCallback(_window, &CGemsGlfwInputAdapter::cursorPosCallback);
        this->_previousCursorEnterCallback = glfwSetCursorEnterCallback(_window, &CGemsGlfwInputAdapter::cursorEnterCallback);
        this->_previousCharCallback = glfwSetCharCallback(_window, &CGemsGlfwInputAdapter::charCallback);
    }

    CGemsGlfwInputAdapter::~CGemsGlfwInputAdapter() {
        if (_window == nullptr) {
            return;
        }

        glfwSetCharCallback(_window, this->_previousCharCallback);
        glfwSetKeyCallback(_window, this->_previousKeyCallback);
        glfwSetMouseButtonCallback(_window, this->_previousMouseButtonCallback);
        glfwSetScrollCallback(_window, this->_previousScrollCallback);
        glfwSetCursorPosCallback(_window, this->_previousCursorPosCallback);
        glfwSetCursorEnterCallback(_window, this->_previousCursorEnterCallback);

        if (const auto it = InputAdapters.find(_window); it != InputAdapters.end() && it->second == this) {
            InputAdapters.erase(it);
        }
    }

    CGemsGlfwInputAdapter* CGemsGlfwInputAdapter::get(GLFWwindow* window) {
        const auto it = InputAdapters.find(window);
        if (it == InputAdapters.end()) {
            return nullptr;
        }
        return it->second;
    }

    void CGemsGlfwInputAdapter::charCallback(GLFWwindow* window, const unsigned int codepoint) {
        if (const auto* adapter = get(window)) {
            adapter->_input.keyboard().onCharCallback(codepoint);
        }
    }

    void CGemsGlfwInputAdapter::keyCallback(GLFWwindow* window, const int key, const int scancode, const int action, const int mods) {
        if (const auto* adapter = get(window)) {
            adapter->_input.keyboard().onKeyEvent(key, action);
            if (adapter->_previousKeyCallback != nullptr) {
                adapter->_previousKeyCallback(window, key, scancode, action, mods);
            }
        }
    }

    void CGemsGlfwInputAdapter::mouseButtonCallback(GLFWwindow* window, const int button, const int action, const int mods) {
        if (const auto* adapter = get(window)) {
            adapter->_input.mouse().onButtonEvent(button, action);
            if (adapter->_previousMouseButtonCallback != nullptr) {
                adapter->_previousMouseButtonCallback(window, button, action, mods);
            }
        }
    }

    void CGemsGlfwInputAdapter::scrollCallback(GLFWwindow* window, const double xOffset, const double yOffset) {
        if (const auto* adapter = get(window)) {
            adapter->_input.mouse().onScrollEvent(xOffset, yOffset);
            if (adapter->_previousScrollCallback != nullptr) {
                adapter->_previousScrollCallback(window, xOffset, yOffset);
            }
        }
    }

    void CGemsGlfwInputAdapter::cursorPosCallback(GLFWwindow* window, const double x, const double y) {
        if (const auto* adapter = get(window)) {
            adapter->_input.mouse().onPositionEvent(x, y);
            if (adapter->_previousCursorPosCallback != nullptr) {
                adapter->_previousCursorPosCallback(window, x, y);
            }
        }
    }

    void CGemsGlfwInputAdapter::cursorEnterCallback(GLFWwindow* window, const int entered) {
        if (const auto* adapter = get(window)) {
            adapter->_input.mouse().onEnterEvent(entered == GLFW_TRUE);
            if (adapter->_previousCursorEnterCallback != nullptr) {
                adapter->_previousCursorEnterCallback(window, entered);
            }
        }
    }

    CGemsInput::CGemsInput(const window::CGemsGlfwWindow& window) {
        this->_glfwAdapter = std::make_unique<CGemsGlfwInputAdapter>(window.glfwWindowDescriptor(), *this);
    }

    void CGemsInput::update(const double deltaTime) {
        this->_keyboard.update(deltaTime);
        this->_mouse.update(deltaTime);
    }

    std::unique_ptr<CGemsInput> ClientInput{};

    void setupInput(const window::CGemsGlfwWindow& window) {
        ClientInput = std::make_unique<CGemsInput>(window);
    }

    void updateInput(const double deltaTime) {
        if (ClientInput == nullptr) {
            return;
        }
        glfwPollEvents();
        ClientInput->update(deltaTime);

        if (auto* ptr = ApiBridge->getHandlersRegistry().inputHandler()) {
            ptr->onUpdateInput(deltaTime);
        }
    }

    void destroyInput() {
        ClientInput.reset();
    }
}
