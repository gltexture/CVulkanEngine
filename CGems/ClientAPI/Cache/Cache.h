//
// Created by gltex on 25.11.2026.
//

#pragma once

#include <memory>

#include "ClientAPI/API.h"
#include "ClientAPI/Assets/Assets.h"
#include "ClientAPI/Utility/IO.h"

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge;
}

namespace cgems::client {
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


    private:
        DECLARE_BRIDGE
        PIMPL(CAssetCache)
    };
}
