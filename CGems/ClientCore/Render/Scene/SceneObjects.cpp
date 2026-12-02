//
// Created by ded on 24.09.2026.
//

#include "SceneObjects.h"

#include <string>
#include <utility>

#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render::entity {
    CGemsSceneEntity::CGemsSceneEntity(const std::string_view id, const std::string_view modelId) : _id(id), _modelId(modelId) {
    }

    CGemsSceneEntity::~CGemsSceneEntity() {
    }

    CGemsSceneEntitiesCollection::CGemsSceneEntitiesCollection() {
        log::info("Destroying scene_geometry entities");
    }

    void CGemsSceneEntitiesCollection::addEntity(CGemsSceneEntity&& entity) {
        this->_entities.emplace(entity.id(), std::move(entity));
    }

    bool CGemsSceneEntitiesCollection::hasEntity(const std::string_view id) const {
        return this->_entities.contains(std::string {id});
    }
}
