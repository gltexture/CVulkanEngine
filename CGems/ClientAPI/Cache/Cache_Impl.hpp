//
// Created by gltex on 25.11.2026.
//

#pragma once

namespace cgems::client::cache {
    class CGemsCacheCollection;
}

namespace cgems::client::api::cache {
    struct CAssetCache::Impl {
        explicit Impl(client::cache::CGemsCacheCollection& cacheCollection) : _cacheCollection{cacheCollection} {}
        client::cache::CGemsCacheCollection& _cacheCollection;
    };
}
