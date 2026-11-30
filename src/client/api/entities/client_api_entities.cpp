//
// Created by gltex on 25.11.2026.
//

#include "client_api_entities.h"

#include "client/api/assets/client_api_assets.h"
#include "client/render/scene/vulkan_scene_objects.h"

namespace cgems::client::api::entities {
    CSceneEntity::CSceneEntity(render::entity::CGemsSceneEntity& entity) : _entity(entity) {
    }

    std::string_view CSceneEntity::id() const noexcept {
        return _entity.id();
    }

    std::string_view CSceneEntity::modelId() const noexcept {
        return _entity.modelId();
    }

    const CEntityTransform& CSceneEntity::transform() const noexcept {
        return _entity.transform();
    }

    CEntityTransform& CSceneEntity::transform() noexcept {
        return _entity.transform();
    }
}

namespace cgems::client::api::entities {
    CSceneEntitiesCollection::CSceneEntitiesCollection(render::entity::CGemsSceneEntitiesCollection& entities) : _entities(entities) {
    }

    CSceneEntity CSceneEntitiesCollection::addEntity(const std::string_view id, const assets::ModelId& modelId) const {
        render::entity::CGemsSceneEntity entity {id, modelId.value};
        this->_entities.addEntity(std::move(entity));
        return CSceneEntity {this->_entities.entities().at(std::string{id})};
    }

    bool CSceneEntitiesCollection::hasEntity(const std::string_view id) const {
        return this->_entities.hasEntity(id);
    }
}
