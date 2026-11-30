//
// Created by gltex on 25.11.2026.
//

#pragma once
#include "client/api/assets/client_api_assets.h"
#include "core/utility/system.h"

namespace cgems::client::render::entity {
    struct CGemsEntityTransform;
    class CGemsSceneEntity;
    class CGemsSceneEntitiesCollection;
}

DECLARE_BRIDGE_FS

namespace cgems::client::api::entities {
    using CEntityTransform = render::entity::CGemsEntityTransform;

    class CSceneEntity {
    public:
        explicit CSceneEntity(render::entity::CGemsSceneEntity& entity);

        [[nodiscard]] std::string_view id() const noexcept;
        [[nodiscard]] assets::ModelId modelId() const noexcept;

        [[nodiscard]] const CEntityTransform& transform() const noexcept;
        [[nodiscard]] CEntityTransform& transform() noexcept;

    private:
        render::entity::CGemsSceneEntity& _entity;
    };

    class CSceneEntitiesCollection {
    public:
        ~CSceneEntitiesCollection() = default;

        CLASS_NO_COPY_NO_MOVE(CSceneEntitiesCollection);

        [[nodiscard]] CSceneEntity addEntity(std::string_view id, const assets::ModelId &modelId) const;
        [[nodiscard]] bool hasEntity(std::string_view id) const;

    private:
        DECLARE_BRIDGE
        explicit CSceneEntitiesCollection(render::entity::CGemsSceneEntitiesCollection& entities);
        render::entity::CGemsSceneEntitiesCollection& _entities;
    };
}
