//
// Created by gltex on 24.11.2026.
//

#pragma once

#include <vector>

namespace cgems::client::api::assets {
    struct CAssetPreloadRegistry::Impl {
        std::vector<ModelPreloadRequest> _modelRequests;
        std::vector<TexturePreloadRequest> _textureRequests;
    };
}