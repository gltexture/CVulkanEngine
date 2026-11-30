//
// Created by gltex on 23.11.2026.
//

#pragma once
#include "client/api/client_api.h"
#include "core/utility/system.h"
#include "glm/vec2.hpp"

namespace cgems::client::input {
    class CGemsInput;
    class CGemsMouse;
    class CGemsKeyboard;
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

        PIMPL(CKeyboard)
    private:
        DECLARE_BRIDGE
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

        PIMPL(CMouse)
    private:
        DECLARE_BRIDGE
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
