//
// Created by gltex on 24.11.2026.
//

#include "IO.h"

#include "CommonCore/utility/io.h"

namespace cgems::client::api::io {
    CResourcePath::operator cgems::io::CGemsResourcePath() const {
        return cgems::io::CGemsResourcePath {this->_path};
    }
}
