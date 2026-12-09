//
// Created by gltex on 03.12.2026.
//
#pragma once

#include "CommonCore/Physics/JoltCore.h"
#include "CommonCore/Utility/System.h"

namespace cgems::server::simulation {
    static constexpr float PHYSICS_TICK = 1.0f / 60.0f;

    class CGemsPhysicsSimulation {
    public:
        CGemsPhysicsSimulation();
        ~CGemsPhysicsSimulation();

        CLASS_NO_COPY_NO_MOVE(CGemsPhysicsSimulation)

        void runPhysicsLoop();

        void stopPhysicsLoop() {
            this->_stopFlag = true;
        }

        [[nodiscard]] const physics::CGemsJoltSystem& joltSystem() const {
            return *_joltSystem;
        }

        [[nodiscard]] physics::CGemsJoltSystem& joltSystem() {
            return *_joltSystem;
        }

        [[nodiscard]] const physics::CGemsPhysicsWorld& physicsWorld() const {
            return *_physicsWorld;
        }

        [[nodiscard]] physics::CGemsPhysicsWorld& physicsWorld() {
            return *_physicsWorld;
        }

    protected:
        void update(float deltaTime);

    private:
        std::unique_ptr<physics::CGemsJoltSystem> _joltSystem;
        std::unique_ptr<physics::CGemsPhysicsWorld> _physicsWorld;
        float _accumulator = 0.0f;
        bool _stopFlag = false;
    };
}