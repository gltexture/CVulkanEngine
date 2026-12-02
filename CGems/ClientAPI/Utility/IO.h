//
// Created by gltex on 24.11.2026.
//

#pragma once

#include <filesystem>
#include <utility>

#include "CommonCore/Utility/System.h"

namespace cgems::io {
    class CGemsResourcePath;
}

namespace cgems::client::api::io {
    class CResourcePath {
    public:
        explicit CResourcePath(std::filesystem::path path)
            : _path{std::move(path)} {}

        CLASS_DEFAULT_COPY_DEFAULT_MOVE(CResourcePath)

        explicit operator cgems::io::CGemsResourcePath() const;

        [[nodiscard]] const std::filesystem::path& path() const noexcept {
            return _path;
        }

    private:
        std::filesystem::path _path;
    };
}
