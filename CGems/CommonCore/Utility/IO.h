//
// Created by ded on 22.10.2026.
//

#pragma once

#include <filesystem>
#include <string_view>
#include <utility>

#include "Exceptions.h"
#include "System.h"

namespace cgems::io {
    inline const std::filesystem::path SOURCE{"source"};
    inline const std::filesystem::path COMPILED{"compiled"};
    inline const std::filesystem::path SHADERS{"shaders"};
    inline const std::filesystem::path TEXTURES{"textures"};
    inline const std::filesystem::path MODELS{"models"};
    inline const std::filesystem::path RESOURCES{"resources"};

    inline const std::filesystem::path OUTPUT_CLIENT{"output_client"};
    inline const std::filesystem::path OUTPUT_SERVER{"output_server"};
    inline const std::filesystem::path LOGS{"logs"};
    inline const std::filesystem::path CRASH_LOGS{"crash_logs"};

    inline const std::filesystem::path SHADERS_SOURCE{SHADERS / SOURCE};
    inline const std::filesystem::path SHADERS_COMPILED{SHADERS / COMPILED};

    inline const std::filesystem::path MODELS_COMPILED{MODELS / COMPILED};
    inline const std::filesystem::path MODELS_SOURCE{MODELS / SOURCE};

    inline const std::filesystem::path ERROR_TEXTURE{TEXTURES / "default.png"};

    inline constexpr std::string_view IDX_BIN{"idx.bin"};
    inline constexpr std::string_view VTX_BIN{"vtx.bin"};
    inline constexpr std::string_view CACHE_BIN{"cache.bin"};
    inline constexpr std::string_view MODEL_JSON{"model.json"};
    inline constexpr std::string_view MATERIAL_JSON{"material.json"};

    class CGemsResourcePath {
    public:
        explicit CGemsResourcePath() = default;

        explicit CGemsResourcePath(std::filesystem::path path) : _path(std::move(path)) {
            //if (this->_path.empty()) {
            //    throw exc::CGemsException("Resource path is empty");
            //}
            if (this->_path.is_absolute()) {
                throw exc::CGemsException("ResourcePath must be relative");
            }
        }

        [[nodiscard]] CGemsResourcePath operator/(const CGemsResourcePath& other) const {
            return CGemsResourcePath{_path / other._path};
        }

        [[nodiscard]] CGemsResourcePath operator/(const std::filesystem::path& other) const {
            return CGemsResourcePath{_path / other};
        }

        explicit operator std::filesystem::path() const {
            return _path;
        }

        [[nodiscard]] bool isEmpty() const {
            return _path.empty();
        }

        CGemsResourcePath(const CGemsResourcePath&) = default;

        CGemsResourcePath& operator=(const CGemsResourcePath&) = default;

        CGemsResourcePath(CGemsResourcePath&&) = default;

        CGemsResourcePath& operator=(CGemsResourcePath&&) = default;

        [[nodiscard]] const std::filesystem::path& path() const noexcept {
            return _path;
        }

    private:
        std::filesystem::path _path;
    };

    class CGemsResourceResolver {
    public:
        explicit CGemsResourceResolver(std::filesystem::path&& root) : _root(std::filesystem::absolute(std::move(root)).lexically_normal()) {
        }

        [[nodiscard]] std::filesystem::path operator/(const std::filesystem::path& resourcePath) const {
            return resolve(resourcePath);
        }

        [[nodiscard]] std::filesystem::path operator/(const CGemsResourcePath& resourcePath) const {
            return resolve(resourcePath.path());
        }

        CLASS_NO_COPY_NO_MOVE(CGemsResourceResolver)

        [[nodiscard]] std::filesystem::path resolve(const std::filesystem::path& resourcePath) const;

        [[nodiscard]] const std::filesystem::path& root() const noexcept {
            return _root;
        }

    private:
        std::filesystem::path _root;
    };

    std::filesystem::path getExecutableDirectory();

#ifdef CGEMS_DEV_MODE
    inline CGemsResourceResolver RS_RESOLVER{getExecutableDirectory().parent_path() / RESOURCES};
#else
    inline CGemsResourceResolver RS_RESOLVER{getExecutableDirectory() / RESOURCES};
#endif

#ifdef CGEMS_DEV_MODE
    inline CGemsResourceResolver ROOT_RESOLVER{getExecutableDirectory().parent_path()};
#else
    inline CGemsResourceResolver ROOT_RESOLVER{getExecutableDirectory()};
#endif
}
