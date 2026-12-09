//
// Created by ded on 20.11.2026.
//

#pragma once

#include <memory>

#include "CommonCore/Utility/System.h"

namespace cgems::server {
    namespace service {
        class CGemsServerService;
    }

    namespace simulation {
        class CGemsPhysicsSimulation;
    }

    class CGemsServerRuntime {
    public:
        explicit CGemsServerRuntime();

        ~CGemsServerRuntime();

        CLASS_NO_COPY_NO_MOVE(CGemsServerRuntime)

        void runServerLoop();

    protected:
        void runPhysicsInMainThread();
        void runServiceInSeparateThread();

    private:
        std::unique_ptr<service::CGemsServerService> _service;
        std::unique_ptr<simulation::CGemsPhysicsSimulation> _physicsSimulation;
        bool _initialized = false;
    };
}
