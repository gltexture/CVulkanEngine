//
// Created by gltex on 18.12.2026.
//

#pragma once

namespace cgems::ecs::buffer {
    inline void CreateEntityCommand::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        commandBuffer._deferredEntities.at(this->_deferredID._index) = world.createEntity();
    }

    template<registry::ECSComponent Component>
    void AddComponentCommand<Component>::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        const auto entityID = commandBuffer.resolveEntity(this->_entity);
        world.addComponent<Component>(entityID) = std::move(this->_component);
    }

    inline void DestroyEntityCommand::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        const auto entityID = commandBuffer.resolveEntity(this->_entity);
        world.destroyEntity(entityID);
    }

    template<registry::ECSComponent Component>
    void RemoveComponentCommand<Component>::execute(world::CGemsECSWorld& world, CGemsECSCommandBuffer& commandBuffer) {
        const auto entityID = commandBuffer.resolveEntity(this->_entity);
        world.removeComponent<Component>(entityID);
    }
}
