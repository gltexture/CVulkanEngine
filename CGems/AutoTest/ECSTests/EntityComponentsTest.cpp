//
// Created by gltex on 19.12.2026.
//

#include <gtest/gtest.h>

#include "CommonCore/ECS/ECSworld.h"

namespace cgems::ecs::world {
    struct Position {
        float x{};
        float y{};

        bool operator==(const Position&) const = default;
    };

    struct Velocity {
        float x{};
        float y{};

        bool operator==(const Velocity&) const = default;
    };

    struct Health {
        int value{};

        bool operator==(const Health&) const = default;
    };

    struct Name {
        std::string value;

        bool operator==(const Name&) const = default;
    };
    
    class ECSEntityComponentsTests : public testing::Test {

    };
}