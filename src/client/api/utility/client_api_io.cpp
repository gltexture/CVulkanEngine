//
// Created by gltex on 24.11.2026.
//

#include "client_api_io.h"

#include "core/utility/io.h"

namespace cgems::client::api::io {
    CResourcePath::operator cgems::io::CGemsResourcePath() const {
        return cgems::io::CGemsResourcePath {this->_path};
    }
}
