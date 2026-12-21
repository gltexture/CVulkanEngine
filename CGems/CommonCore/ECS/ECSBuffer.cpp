//
// Created by gltex on 18.12.2026.
//

#include "ECSBuffer.h"

#include "ECSWorld.h"

namespace cgems::ecs::buffer {
    inline void CreateEntityCommand::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        commandBuffer._deferredEntities.at(this->_deferredID._index) = world.createEntity();
    }

    inline void DestroyEntityCommand::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        const auto entityID = commandBuffer.resolveEntity(this->_entity);
        if (!world.hasEntity(entityID)) {
            throw exc::CGemsException("World doesn't contain entity {}, that was resolved in command buffer!", entityID._index);
        }
        world.destroyEntity(entityID);
    }
}