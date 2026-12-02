//
// Created by gltex on 25.11.2026.
//

#pragma once

namespace cgems::client::cache::manager {
    class CGemsCacheCollection;
}

namespace cgems::client::api::cache {
    struct CAssetCache::Impl {
        explicit Impl(client::cache::manager::CGemsCacheCollection& cacheCollection) : _cacheCollection{cacheCollection} {}
        client::cache::manager::CGemsCacheCollection& _cacheCollection;
    };
}
