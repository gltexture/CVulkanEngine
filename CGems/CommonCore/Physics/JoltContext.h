//
// Created by gltex on 20.11.2026.
//

#pragma once

#include "JoltCore.h"

namespace cgems::physics::context {
    class CGemsJoltContext {
    public:
        CGemsJoltContext();
        ~CGemsJoltContext();

        CLASS_NO_COPY_NO_MOVE(CGemsJoltContext);

        [[nodiscard]] core::CGemsJoltSystem& joltSystem() {
            return _joltSystem;
        }

        [[nodiscard]] core::CGemsPhysicsWorld& joltWorld() {
            return _joltWorld;
        }

        [[nodiscard]] const core::CGemsJoltSystem& joltSystem() const {
            return _joltSystem;
        }

        [[nodiscard]] const core::CGemsPhysicsWorld& joltWorld() const {
            return _joltWorld;
        }

    private:
        core::CGemsJoltSystem _joltSystem {};
        core::CGemsPhysicsWorld _joltWorld {};
    };
}
