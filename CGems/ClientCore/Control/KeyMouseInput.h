#pragma once

#include <array>
#include <functional>
#include <memory>
#include <queue>
#include <unordered_map>
#include <vector>

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <glm/glm.hpp>

#include "CommonCore/Utility/System.h"

namespace cgems::client::api::input {
    class CClientInput;
}

namespace cgems::client::window {
    class CGemsGlfwWindow;
}

namespace cgems::client::input {
    using GLFW_Key = int;
    using GLFW_Button = int;
    using GLFW_Action = int;

    struct CGemsInputState {
        bool _down = false;
        bool _justPressed = false;
        bool _justReleased = false;
    };

    struct CGemsEventPress {
        GLFW_Key _key;
        GLFW_Action _action;
    };

    class CGemsMouse {
    public:
        using ButtonCallback = std::function<void(int, int)>;
        using ScrollCallback = std::function<void(double, double)>;

        CGemsMouse() = default;

        void update(double deltaTime);

        void onButtonEvent(GLFW_Button button, int action);
        void onPositionEvent(double x, double y);
        void onEnterEvent(bool entered);
        void onScrollEvent(double xOffset, double yOffset) const;

        void registerButtonCallback(GLFW_Button button, ButtonCallback callback);
        void registerUniversalButtonCallback(ButtonCallback callback);
        void registerScrollCallback(ScrollCallback callback);

        [[nodiscard]] bool isDown(GLFW_Button button) const;
        [[nodiscard]] bool isButtonJustPressed(GLFW_Button button) const;
        [[nodiscard]] bool isButtonJustReleased(GLFW_Button button) const;

        [[nodiscard]] glm::ivec2 previousPosition() const {
            return _previousPosition;
        }

        [[nodiscard]] glm::ivec2 currentPosition() const {
            return _currentPosition;
        }

        [[nodiscard]] glm::ivec2 deltaPosition() const {
            return _deltaPosition;
        }

        [[nodiscard]] bool insideWindow() const {
            return _insideWindow;
        }

    private:
        std::array<CGemsInputState, GLFW_MOUSE_BUTTON_LAST + 1> _buttonStates{};

        glm::ivec2 _previousPosition{};
        glm::ivec2 _currentPosition{};
        glm::ivec2 _deltaPosition{};

        bool _insideWindow{};

        std::unordered_multimap<GLFW_Button, ButtonCallback> _buttonCallbacks{};
        std::vector<ButtonCallback> _universalButtonCallbacks{};
        std::vector<ScrollCallback> _scrollCallbacks{};

        std::queue<CGemsEventPress> _eventQueue{};
    };

    class CGemsKeyboard {
    public:
        using KeyCallback = std::function<void(int, int)>;
        using CharCallback = std::function<void(int)>;

        CGemsKeyboard() = default;

        void update(double deltaTime);

        void onKeyEvent(GLFW_Key key, int action);
        void onCharCallback(unsigned int codepoint) const;

        void registerCharCallback(const CharCallback& callback);
        void registerKeyCallback(GLFW_Key key, KeyCallback callback);
        void registerUniversalKeyCallback(KeyCallback callback);

        [[nodiscard]] bool isDown(GLFW_Key key) const;
        [[nodiscard]] bool isJustPressed(GLFW_Key key) const;
        [[nodiscard]] bool isJustReleased(GLFW_Key key) const;

    private:
        std::array<CGemsInputState, GLFW_KEY_LAST + 1> _states{};

        std::unordered_multimap<GLFW_Key, KeyCallback> _keyCallbacks{};
        std::vector<KeyCallback> _universalKeyCallbacks{};
        std::vector<CharCallback> _charCallbacks{};

        std::queue<CGemsEventPress> _eventQueue{};
    };

    class CGemsInput;

    class CGemsGlfwInputAdapter {
    public:
        CGemsGlfwInputAdapter(GLFWwindow* window, CGemsInput& input);
        ~CGemsGlfwInputAdapter();

        CLASS_NO_COPY_NO_MOVE(CGemsGlfwInputAdapter)

    private:
        GLFWwindow* _window{};
        CGemsInput& _input;

        GLFWkeyfun _previousKeyCallback{};
        GLFWmousebuttonfun _previousMouseButtonCallback{};
        GLFWscrollfun _previousScrollCallback{};
        GLFWcursorposfun _previousCursorPosCallback{};
        GLFWcursorenterfun _previousCursorEnterCallback{};
        GLFWcharfun _previousCharCallback{};

        static CGemsGlfwInputAdapter* get(GLFWwindow* window);

        static void charCallback(GLFWwindow* window, unsigned int codepoint);
        static void keyCallback(GLFWwindow* window, GLFW_Key key, int scancode, int action, int mods);
        static void mouseButtonCallback(GLFWwindow* window, GLFW_Button button, int action, int mods);
        static void scrollCallback(GLFWwindow* window, double xOffset, double yOffset);
        static void cursorPosCallback(GLFWwindow* window, double x, double y);
        static void cursorEnterCallback(GLFWwindow* window, int entered);
    };

    class CGemsInput {
    public:
        explicit CGemsInput(const window::CGemsGlfwWindow& window);

        ~CGemsInput() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsInput)

        void update(double deltaTime);

        [[nodiscard]] CGemsKeyboard& keyboard() noexcept {
            return _keyboard;
        }

        [[nodiscard]] const CGemsKeyboard& keyboard() const noexcept {
            return _keyboard;
        }

        [[nodiscard]] CGemsMouse& mouse() noexcept {
            return _mouse;
        }

        [[nodiscard]] const CGemsMouse& mouse() const noexcept {
            return _mouse;
        }

    private:
        CGemsKeyboard _keyboard;
        CGemsMouse _mouse;

        std::unique_ptr<CGemsGlfwInputAdapter> _glfwAdapter;
    };

    extern std::unique_ptr<CGemsInput> ClientInput;

    void setupInput(const window::CGemsGlfwWindow& window);

    void updateInput(double deltaTime);

    void destroyInput();
}

namespace cgems::client::imgui_utils {
    inline ImGuiKey getImKey(const int key) {
        switch (key) {
            case GLFW_KEY_TAB: return ImGuiKey_Tab;
            case GLFW_KEY_LEFT: return ImGuiKey_LeftArrow;
            case GLFW_KEY_RIGHT: return ImGuiKey_RightArrow;
            case GLFW_KEY_UP: return ImGuiKey_UpArrow;
            case GLFW_KEY_DOWN: return ImGuiKey_DownArrow;
            case GLFW_KEY_PAGE_UP: return ImGuiKey_PageUp;
            case GLFW_KEY_PAGE_DOWN: return ImGuiKey_PageDown;
            case GLFW_KEY_HOME: return ImGuiKey_Home;
            case GLFW_KEY_END: return ImGuiKey_End;
            case GLFW_KEY_INSERT: return ImGuiKey_Insert;
            case GLFW_KEY_DELETE: return ImGuiKey_Delete;
            case GLFW_KEY_BACKSPACE: return ImGuiKey_Backspace;
            case GLFW_KEY_SPACE: return ImGuiKey_Space;
            case GLFW_KEY_ENTER: return ImGuiKey_Enter;
            case GLFW_KEY_ESCAPE: return ImGuiKey_Escape;
            case GLFW_KEY_APOSTROPHE: return ImGuiKey_Apostrophe;
            case GLFW_KEY_COMMA: return ImGuiKey_Comma;
            case GLFW_KEY_MINUS: return ImGuiKey_Minus;
            case GLFW_KEY_PERIOD: return ImGuiKey_Period;
            case GLFW_KEY_SLASH: return ImGuiKey_Slash;
            case GLFW_KEY_SEMICOLON: return ImGuiKey_Semicolon;
            case GLFW_KEY_EQUAL: return ImGuiKey_Equal;
            case GLFW_KEY_LEFT_BRACKET: return ImGuiKey_LeftBracket;
            case GLFW_KEY_BACKSLASH: return ImGuiKey_Backslash;
            case GLFW_KEY_RIGHT_BRACKET: return ImGuiKey_RightBracket;
            case GLFW_KEY_GRAVE_ACCENT: return ImGuiKey_GraveAccent;
            case GLFW_KEY_CAPS_LOCK: return ImGuiKey_CapsLock;
            case GLFW_KEY_SCROLL_LOCK: return ImGuiKey_ScrollLock;
            case GLFW_KEY_NUM_LOCK: return ImGuiKey_NumLock;
            case GLFW_KEY_PRINT_SCREEN: return ImGuiKey_PrintScreen;
            case GLFW_KEY_PAUSE: return ImGuiKey_Pause;
            case GLFW_KEY_KP_0: return ImGuiKey_Keypad0;
            case GLFW_KEY_KP_1: return ImGuiKey_Keypad1;
            case GLFW_KEY_KP_2: return ImGuiKey_Keypad2;
            case GLFW_KEY_KP_3: return ImGuiKey_Keypad3;
            case GLFW_KEY_KP_4: return ImGuiKey_Keypad4;
            case GLFW_KEY_KP_5: return ImGuiKey_Keypad5;
            case GLFW_KEY_KP_6: return ImGuiKey_Keypad6;
            case GLFW_KEY_KP_7: return ImGuiKey_Keypad7;
            case GLFW_KEY_KP_8: return ImGuiKey_Keypad8;
            case GLFW_KEY_KP_9: return ImGuiKey_Keypad9;
            case GLFW_KEY_KP_DECIMAL: return ImGuiKey_KeypadDecimal;
            case GLFW_KEY_KP_DIVIDE: return ImGuiKey_KeypadDivide;
            case GLFW_KEY_KP_MULTIPLY: return ImGuiKey_KeypadMultiply;
            case GLFW_KEY_KP_SUBTRACT: return ImGuiKey_KeypadSubtract;
            case GLFW_KEY_KP_ADD: return ImGuiKey_KeypadAdd;
            case GLFW_KEY_KP_ENTER: return ImGuiKey_KeypadEnter;
            case GLFW_KEY_KP_EQUAL: return ImGuiKey_KeypadEqual;
            case GLFW_KEY_LEFT_SHIFT: return ImGuiKey_LeftShift;
            case GLFW_KEY_LEFT_CONTROL: return ImGuiKey_LeftCtrl;
            case GLFW_KEY_LEFT_ALT: return ImGuiKey_LeftAlt;
            case GLFW_KEY_LEFT_SUPER: return ImGuiKey_LeftSuper;
            case GLFW_KEY_RIGHT_SHIFT: return ImGuiKey_RightShift;
            case GLFW_KEY_RIGHT_CONTROL: return ImGuiKey_RightCtrl;
            case GLFW_KEY_RIGHT_ALT: return ImGuiKey_RightAlt;
            case GLFW_KEY_RIGHT_SUPER: return ImGuiKey_RightSuper;
            case GLFW_KEY_MENU: return ImGuiKey_Menu;
            case GLFW_KEY_0: return ImGuiKey_0;
            case GLFW_KEY_1: return ImGuiKey_1;
            case GLFW_KEY_2: return ImGuiKey_2;
            case GLFW_KEY_3: return ImGuiKey_3;
            case GLFW_KEY_4: return ImGuiKey_4;
            case GLFW_KEY_5: return ImGuiKey_5;
            case GLFW_KEY_6: return ImGuiKey_6;
            case GLFW_KEY_7: return ImGuiKey_7;
            case GLFW_KEY_8: return ImGuiKey_8;
            case GLFW_KEY_9: return ImGuiKey_9;
            case GLFW_KEY_A: return ImGuiKey_A;
            case GLFW_KEY_B: return ImGuiKey_B;
            case GLFW_KEY_C: return ImGuiKey_C;
            case GLFW_KEY_D: return ImGuiKey_D;
            case GLFW_KEY_E: return ImGuiKey_E;
            case GLFW_KEY_F: return ImGuiKey_F;
            case GLFW_KEY_G: return ImGuiKey_G;
            case GLFW_KEY_H: return ImGuiKey_H;
            case GLFW_KEY_I: return ImGuiKey_I;
            case GLFW_KEY_J: return ImGuiKey_J;
            case GLFW_KEY_K: return ImGuiKey_K;
            case GLFW_KEY_L: return ImGuiKey_L;
            case GLFW_KEY_M: return ImGuiKey_M;
            case GLFW_KEY_N: return ImGuiKey_N;
            case GLFW_KEY_O: return ImGuiKey_O;
            case GLFW_KEY_P: return ImGuiKey_P;
            case GLFW_KEY_Q: return ImGuiKey_Q;
            case GLFW_KEY_R: return ImGuiKey_R;
            case GLFW_KEY_S: return ImGuiKey_S;
            case GLFW_KEY_T: return ImGuiKey_T;
            case GLFW_KEY_U: return ImGuiKey_U;
            case GLFW_KEY_V: return ImGuiKey_V;
            case GLFW_KEY_W: return ImGuiKey_W;
            case GLFW_KEY_X: return ImGuiKey_X;
            case GLFW_KEY_Y: return ImGuiKey_Y;
            case GLFW_KEY_Z: return ImGuiKey_Z;
            case GLFW_KEY_F1: return ImGuiKey_F1;
            case GLFW_KEY_F2: return ImGuiKey_F2;
            case GLFW_KEY_F3: return ImGuiKey_F3;
            case GLFW_KEY_F4: return ImGuiKey_F4;
            case GLFW_KEY_F5: return ImGuiKey_F5;
            case GLFW_KEY_F6: return ImGuiKey_F6;
            case GLFW_KEY_F7: return ImGuiKey_F7;
            case GLFW_KEY_F8: return ImGuiKey_F8;
            case GLFW_KEY_F9: return ImGuiKey_F9;
            case GLFW_KEY_F10: return ImGuiKey_F10;
            case GLFW_KEY_F11: return ImGuiKey_F11;
            case GLFW_KEY_F12: return ImGuiKey_F12;
            default: return ImGuiKey_None;
        }
    }
}