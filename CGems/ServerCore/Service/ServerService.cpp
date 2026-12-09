//
// Created by gltex on 03.12.2026.
//

#include "ServerService.h"

#include "CommonCore/Utility/Logging.h"

namespace cgems::server::service {
    CGemsServerService::CGemsServerService() {
    }

    CGemsServerService::~CGemsServerService() {
    }

    void CGemsServerService::runServiceThread() {
        log::info("Running server-service loop");
        this->_serviceThread = std::jthread([this](const std::stop_token& stopToken) {
                while (!stopToken.stop_requested()) {
                    this->update();
                }
            }
        );
    }

    void CGemsServerService::update() {
    }
}
