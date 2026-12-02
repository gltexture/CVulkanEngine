//
// Created by gltex on 25.11.2026.
//

#pragma once

#include "ClientAPI/Entities/Entities.h"

namespace cgems::client::entity {
    struct CGemsEntityTransform;
    class CGemsSceneEntity;
    class CGemsSceneEntitiesCollection;
}

namespace cgems::client::api::entities {
    struct CEntityTransform::Impl {
        explicit Impl(entity::CGemsEntityTransform& transform) : _transform{transform} {}
        entity::CGemsEntityTransform& _transform;
    };

    struct CSceneEntity::Impl {
        explicit Impl(entity::CGemsSceneEntity& entity): _entity{entity}, _transform{std::make_unique<CEntityTransform::Impl>(entityTransform())} {}

        [[nodiscard]] entity::CGemsEntityTransform& entityTransform();

        entity::CGemsSceneEntity& _entity;
        CEntityTransform _transform;
    };

    struct CSceneEntitiesCollection::Impl {
        explicit Impl(entity::CGemsSceneEntitiesCollection& entities) : _entities{entities} {}
        entity::CGemsSceneEntitiesCollection& _entities;
    };
}