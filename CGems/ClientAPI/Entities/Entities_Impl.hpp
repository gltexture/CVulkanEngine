//
// Created by gltex on 25.11.2026.
//

#pragma once

#include "ClientAPI/Entities/Entities.h"

namespace cgems::client::render::entity {
    struct CGemsEntityTransform;
    class CGemsSceneEntity;
    class CGemsSceneEntitiesCollection;
}

namespace cgems::client::api::entities {
    struct CEntityTransform::Impl {
        explicit Impl(render::entity::CGemsEntityTransform& transform) : _transform{transform} {}
        render::entity::CGemsEntityTransform& _transform;
    };

    struct CSceneEntity::Impl {
        explicit Impl(render::entity::CGemsSceneEntity& entity): _entity{entity}, _transform{std::make_unique<CEntityTransform::Impl>(entityTransform())} {}

        [[nodiscard]] render::entity::CGemsEntityTransform& entityTransform();

        render::entity::CGemsSceneEntity& _entity;
        CEntityTransform _transform;
    };

    struct CSceneEntitiesCollection::Impl {
        explicit Impl(render::entity::CGemsSceneEntitiesCollection& entities) : _entities{entities} {}
        render::entity::CGemsSceneEntitiesCollection& _entities;
    };
}