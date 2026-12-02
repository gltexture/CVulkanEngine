//
// Created by gltex on 23.11.2026.
//

#include "Input.h"

#include <utility>

#include "ClientCore/Control/KeyMouseInput.h"
#include "Input_Impl.hpp"

namespace cgems::client::api::input {
    CKeyboard::CKeyboard(std::unique_ptr<Impl> impl)
        : _impl{std::move(impl)} {}

    CKeyboard::~CKeyboard() = default;


    bool CKeyboard::isDown(const Key key) const {
        return _impl->_keyboard.isDown(key);
    }

    bool CKeyboard::isJustPressed(const Key key) const {
        return _impl->_keyboard.isJustPressed(key);
    }

    bool CKeyboard::isJustReleased(const Key key) const {
        return _impl->_keyboard.isJustReleased(key);
    }
}

namespace cgems::client::api::input {
    CMouse::CMouse(std::unique_ptr<Impl> impl): _impl{std::move(impl)} {}

    CMouse::~CMouse() = default;


    bool CMouse::isDown(const MouseButton button) const {
        return _impl->_mouse.isDown(button);
    }

    bool CMouse::isJustPressed(const MouseButton button) const {
        return _impl->_mouse.isButtonJustPressed(button);
    }

    bool CMouse::isJustReleased(const MouseButton button) const {
        return _impl->_mouse.isButtonJustReleased(button);
    }

    glm::vec2 CMouse::position() const {
        return _impl->_mouse.currentPosition();
    }

    glm::vec2 CMouse::previousPosition() const {
        return _impl->_mouse.previousPosition();
    }

    glm::vec2 CMouse::deltaPosition() const {
        return _impl->_mouse.deltaPosition();
    }

    bool CMouse::insideWindow() const {
        return _impl->_mouse.insideWindow();
    }
}

namespace cgems::client::api::input {
    CClientInput::CClientInput(CKeyboard keyboard, CMouse mouse)
        : _keyboard{std::move(keyboard)}, _mouse{std::move(mouse)} {}

    CClientInput::~CClientInput() = default;

    const CKeyboard& CClientInput::keyboard() const noexcept {
        return _keyboard;
    }

    const CMouse& CClientInput::mouse() const noexcept {
        return _mouse;
    }
}