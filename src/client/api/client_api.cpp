//
// Created by gltex on 22.11.2026.
//

#include "client_api.h"

#include "client/client_runtime.h"

namespace cgems::client::api {
    void CClient::run(std::unique_ptr<IClientGame> clientGame) {
        system::executeWithExceptionHandling([this, &clientGame] {
            CGemsClientRuntime(std::move(clientGame), std::move(this->_settings));
        });
    }
}
