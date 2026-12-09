//
// Created by gltex on 03.12.2026.
//

#pragma once

#include <thread>
#include <atomic>

namespace cgems::server::service {
    class CGemsServerService {
    public:
        CGemsServerService();
        ~CGemsServerService();

        void runServiceThread();

        void stopServiceThread() {
            this->_serviceThread.request_stop();
        }

    protected:
        void update();

    private:
        std::jthread _serviceThread;
    };
}
