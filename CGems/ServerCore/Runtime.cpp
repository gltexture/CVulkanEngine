//
// Created by ded on 20.11.2026.
//

#include "Runtime.h"

#include "CommonCore/Utility/Logging.h"
#include "Service/ServerService.h"
#include "Simulation/PhysicsSimulation.h"

namespace cgems::server {
    CGemsServerRuntime::CGemsServerRuntime() {
        log::info("Running server runtime");
        this->_service = std::make_unique<service::CGemsServerService>();
        this->_physicsSimulation = std::make_unique<simulation::CGemsPhysicsSimulation>();

        {
            this->runServerLoop();
        }
    }

    CGemsServerRuntime::~CGemsServerRuntime() {
    }

    void CGemsServerRuntime::runServerLoop() {
        log::info("Running server loop");
        this->runServiceInSeparateThread();
        this->runPhysicsInMainThread();
    }

    void CGemsServerRuntime::runPhysicsInMainThread() {
        this->_physicsSimulation->runPhysicsLoop();
    }

    void CGemsServerRuntime::runServiceInSeparateThread() {
        this->_service->runServiceThread();
    }
}