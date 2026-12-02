//
// Created by gltex on 24.11.2026.
//

#pragma once

#include <memory>
#include <string>

#include "ClientAPI/Utility/IO.h"
#include "ClientAPI/API.h"

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge;
}

DECLARE_BRIDGE_FS

namespace cgems::client::api::assets {
    struct ModelId {
        std::string value{};
    };

    struct TextureId {
        std::string value{};
    };

    struct MaterialId {
        std::string value{};
    };

    struct ModelPreloadRequest {
        io::CResourcePath _path;
        ModelId _id {};
    };

    struct TexturePreloadRequest {
        io::CResourcePath _path;
        TextureId _id {};
    };

    class CAssetPreloadRegistry {
    public:
        ~CAssetPreloadRegistry();

        CLASS_NO_COPY_NO_MOVEASSIGN(CAssetPreloadRegistry);

        [[nodiscard]] ModelId preloadModel(const ModelPreloadRequest& request) const;
        [[nodiscard]] TextureId preloadTexture(const TexturePreloadRequest& request) const;

        PIMPL_EMPTY_CONSTRUCTOR(CAssetPreloadRegistry)

    private:
        DECLARE_BRIDGE
    };
}
