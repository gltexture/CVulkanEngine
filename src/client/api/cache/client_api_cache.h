//
// Created by gltex on 25.11.2026.
//

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

#include "client/api/client_api.h"
#include "client/api/assets/client_api_assets.h"
#include "core/utility/system.h"

namespace cgems::client {
    namespace api::io {
        class CResourcePath;
    }

    namespace cache {
        class CGemsCacheCollection;
    }

    class CGemsClientRuntime;
}

DECLARE_BRIDGE_FS

namespace cgems::client::api::cache {
    class CAssetCache {
    public:
        ~CAssetCache();

        CLASS_NO_COPY_NO_MOVEASSIGN(CAssetCache);

        [[nodiscard]] assets::ModelId loadModel(const io::CResourcePath& path);
        [[nodiscard]] assets::TextureId loadTexture(const io::CResourcePath& path);

        [[nodiscard]] bool contains(const assets::ModelId& id) const;
        [[nodiscard]] bool contains(const assets::TextureId& id) const;
        [[nodiscard]] bool contains(const assets::MaterialId& id) const;

        PIMPL(CAssetCache)
    private:
        DECLARE_BRIDGE
    };
}
