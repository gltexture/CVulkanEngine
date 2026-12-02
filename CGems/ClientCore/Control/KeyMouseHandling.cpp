//
// Created by ded on 13.11.2026.
//


#include "KeyMouseInput.h"

#include <vector>

namespace cgems::client::input {
    void CGemsMouse::onButtonEvent(const int button, const int action) {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) {
            return;
        }
        if (action != GLFW_PRESS && action != GLFW_RELEASE) {
            return;
        }
        this->_eventQueue.push({._key = button, ._action = action});

        const auto [begin, end] = this->_buttonCallbacks.equal_range(button);

        std::vector<ButtonCallback> callbacks {};

        for (auto it = begin; it != end; ++it) {
            callbacks.push_back(it->second);
        }

        callbacks.insert(callbacks.end(), _universalButtonCallbacks.begin(), _universalButtonCallbacks.end());

        for (const auto& callback : callbacks) {
            if (callback) {
                callback(button, action);
            }
        }
    }

    void CGemsKeyboard::onKeyEvent(const int key, const int action) {
        if (key < 0 || key > GLFW_KEY_LAST) {
            return;
        }

        if (action == GLFW_PRESS || action == GLFW_RELEASE) {
            this->_eventQueue.push({._key = key, ._action = action});
        }

        const auto [begin, end] = this->_keyCallbacks.equal_range(key);
        std::vector<KeyCallback> callbacks {};

        for (auto it = begin; it != end; ++it) {
            callbacks.push_back(it->second);
        }

        callbacks.insert(callbacks.end(), _universalKeyCallbacks.begin(), _universalKeyCallbacks.end());

        for (const auto& callback : callbacks) {
            if (callback) {
                callback(key, action);
            }
        }
    }

    void CGemsKeyboard::onCharCallback(const unsigned int codepoint) const {
        for (const auto& callback : this->_charCallbacks) {
            if (callback != nullptr) {
                callback(static_cast<int>(codepoint));
            }
        }
    }

    void CGemsMouse::onPositionEvent(const double x, const double y) {
        this->_currentPosition.x = static_cast<int>(x);
        this->_currentPosition.y = static_cast<int>(y);
    }

    void CGemsMouse::onEnterEvent(const bool entered) {
        this->_insideWindow = entered;
    }

    void CGemsMouse::onScrollEvent(const double xOffset, const double yOffset) const {
        for (const auto& callback : this->_scrollCallbacks) {
            if (callback != nullptr) {
                callback(xOffset, yOffset);
            }
        }
    }
}
