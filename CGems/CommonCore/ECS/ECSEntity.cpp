//
// Created by ded on 12.12.2026.
//

#include "ECSEntity.h"

#include "CommonCore/Utility/Exceptions.h"

namespace cgems::ecs::entity {
    EntityID CGemsECSEntityManager::createEntity(const std::size_t worldId) {
        if (!this->_freeIndices.empty()) {
            const auto freeId = this->_freeIndices.back();
            this->_freeIndices.pop_back();
            auto& [_generation, _active] = this->_entities[freeId];
            _active = true;
            return {
                ._index = freeId,
                ._generation = _generation,
                ._worldId = worldId
            };
        }
        const auto nextEntityId = this->_entities.size();
        if (nextEntityId >= this->_entities.max_size()) {
            throw exc::CGemsException("EntityID overflow");
        }
        this->_entities.emplace_back(EntityRecord{
            ._generation = 0,
            ._active = true
        });
        return {
            ._index = nextEntityId,
            ._generation = 0,
            ._worldId = worldId
        };
    }

    bool CGemsECSEntityManager::removeEntity(const EntityID& entityId) {
        if (!this->hasEntity(entityId)) {
            return false;
        }
        this->_freeIndices.emplace_back(entityId._index);
        {
            auto& [_generation, _active] = this->_entities[entityId._index];
            _active = false;
            _generation++;
        }
        return true;
    }

    bool CGemsECSEntityManager::hasEntity(const EntityID& entityId) const noexcept {
        if (entityId._index >= this->_entities.size()) {
            return false;
        }
        const auto& [_generation, _active] = this->_entities[entityId._index];
        return _active && _generation == entityId._generation;
    }
}
