//
// Created by gltex on 22.11.2026.
//

#include "ClientAPI/Api.h"
#include "ClientCore/Runtime.h"

namespace cgems::client::api {
    void CClient::run(std::unique_ptr<IClientGame> clientGame) {
        system::executeWithExceptionHandling([this, &clientGame] {
            CGemsClientRuntime(std::move(clientGame), std::move(this->_settings));
        });
    }
}
