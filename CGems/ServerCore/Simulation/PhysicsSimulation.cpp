//
// Created by gltex on 03.12.2026.
//

#include "PhysicsSimulation.h"

#include "CommonCore/Utility/Logging.h"

namespace cgems::server::simulation {
    CGemsPhysicsSimulation::CGemsPhysicsSimulation() {
        this->_joltSystem = std::make_unique<physics::CGemsJoltSystem>();
        this->_physicsWorld = std::make_unique<physics::CGemsPhysicsWorld>();
    }

    CGemsPhysicsSimulation::~CGemsPhysicsSimulation() = default;

    void CGemsPhysicsSimulation::runPhysicsLoop() {
        using Clock = std::chrono::steady_clock;
        log::info("Running server-physics loop");
        this->_stopFlag = false;
        auto previousTime = Clock::now();
        while (!this->_stopFlag) {
            const auto currentTime = Clock::now();
            const std::chrono::duration<float> deltaTime = currentTime - previousTime;
            previousTime = currentTime;
            this->update(deltaTime.count());
        }
    }

    void CGemsPhysicsSimulation::update(const float deltaTime) {
        this->_accumulator += deltaTime;
        while (_accumulator >= PHYSICS_TICK) {
            this->_physicsWorld->update(PHYSICS_TICK);
            this->_accumulator -= PHYSICS_TICK;
        }
    }
}
