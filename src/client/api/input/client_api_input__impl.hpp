//
// Created by gltex on 26.11.2026.
//

#pragma once

namespace cgems::client::api::input {
    struct CKeyboard::Impl {
        explicit Impl(const client::input::CGemsKeyboard& keyboard)
            : _keyboard{keyboard} {}

        const client::input::CGemsKeyboard& _keyboard;
    };

    struct CMouse::Impl {
        explicit Impl(const client::input::CGemsMouse& mouse) : _mouse{mouse} {}
        const client::input::CGemsMouse& _mouse;
    };
}
