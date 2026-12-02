//
// Created by gltex on 23.11.2026.
//

#pragma once

#include <memory>

#include <glm/vec2.hpp>

#include "ClientAPI/API.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge;
}

DECLARE_BRIDGE_FS

namespace cgems::client::api::input {
    using GLFW_Key = int;
    using GLFW_Button = int;

    using Key = GLFW_Key;
    using MouseButton = GLFW_Button;

    class CKeyboard {
    public:
        ~CKeyboard();

        CLASS_NO_COPY_NO_MOVEASSIGN(CKeyboard);
        CKeyboard(CKeyboard&&) noexcept = default;

        [[nodiscard]] bool isDown(Key key) const;
        [[nodiscard]] bool isJustPressed(Key key) const;
        [[nodiscard]] bool isJustReleased(Key key) const;

    private:
        DECLARE_BRIDGE
         PIMPL(CKeyboard)
        friend class CClientInput;
    };

    class CMouse {
    public:
        ~CMouse();

        CLASS_NO_COPY_NO_MOVEASSIGN(CMouse);
        CMouse(CMouse&&) noexcept = default;

        [[nodiscard]] bool isDown(MouseButton button) const;
        [[nodiscard]] bool isJustPressed(MouseButton button) const;
        [[nodiscard]] bool isJustReleased(MouseButton button) const;

        [[nodiscard]] glm::vec2 position() const;
        [[nodiscard]] glm::vec2 previousPosition() const;
        [[nodiscard]] glm::vec2 deltaPosition() const;

        [[nodiscard]] bool insideWindow() const;


    private:
        DECLARE_BRIDGE
        PIMPL(CMouse)
        friend class CClientInput;
    };

    class CClientInput {
    public:
        ~CClientInput();

        CLASS_NO_COPY_NO_MOVE(CClientInput);

        [[nodiscard]] const CKeyboard& keyboard() const noexcept;
        [[nodiscard]] const CMouse& mouse() const noexcept;

    private:
        DECLARE_BRIDGE
        CClientInput(CKeyboard keyboard, CMouse mouse);

        CKeyboard _keyboard;
        CMouse _mouse;
    };
}
