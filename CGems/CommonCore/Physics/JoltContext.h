//
// Created by gltex on 20.11.2026.
//

#pragma once

#include "JoltCore.h"

namespace cgems::physics {
    class CGemsJoltContext {
    public:
        CGemsJoltContext();
        ~CGemsJoltContext();

        CLASS_NO_COPY_NO_MOVE(CGemsJoltContext);

        [[nodiscard]] CGemsJoltSystem& joltSystem() {
            return _joltSystem;
        }

        [[nodiscard]] CGemsPhysicsWorld& joltWorld() {
            return _joltWorld;
        }

        [[nodiscard]] const CGemsJoltSystem& joltSystem() const {
            return _joltSystem;
        }

        [[nodiscard]] const CGemsPhysicsWorld& joltWorld() const {
            return _joltWorld;
        }

    private:
        CGemsJoltSystem _joltSystem {};
        CGemsPhysicsWorld _joltWorld {};
    };
}
