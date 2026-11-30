//
// Created by gltex on 24.11.2026.
//

#pragma once
#include "input/client_api_input.h"

namespace cgems::client::api {
    class CClientContext {
    public:
        explicit CClientContext(const input::CClientInput& clientInput)
            : _clientInput(clientInput) {}
        ~CClientContext() = default;

        CLASS_NO_COPY_NO_MOVE(CClientContext);

        [[nodiscard]] const input::CClientInput& input() const noexcept;

    private:
        const input::CClientInput& _clientInput;
    };
}
