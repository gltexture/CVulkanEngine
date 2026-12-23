//
// Created by gltex on 18.12.2026.
//

#pragma once

#include "ECSWorld.h"

namespace cgems::ecs::buffer {
    template<registry::CGemsECSComponent Component>
    void AddComponentCommand<Component>::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        const auto entityID = commandBuffer.resolveEntity(this->_entity);
        if (!world.hasEntity(entityID)) {
            throw exc::CGemsException("World doesn't contain entity {}, that was resolved in command buffer!", entityID._index);
        }
        world.addComponent<Component>(entityID) = std::move(this->_component);
    }

    template<registry::CGemsECSComponent Component>
    void RemoveComponentCommand<Component>::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        const auto entityID = commandBuffer.resolveEntity(this->_entity);
        if (!world.hasEntity(entityID)) {
            throw exc::CGemsException("World doesn't contain entity {}, that was resolved in command buffer!", entityID._index);
        }
        world.removeComponent<Component>(entityID);
    }
}
