//
// Created by ded on 12.12.2026.
//

#pragma once

#include "CommonCore/Utility/Exceptions.h"

namespace cgems::ecs::world {
    template<registry::CGemsECSComponent Component>
    registry::ComponentTypeID CGemsECSWorld::registerComponent() {
        return this->_componentsRegistry.registerComponent<Component>();
    }

    template<registry::CGemsECSComponent Component>
    Component& CGemsECSWorld::addComponent(const entity::EntityID& entityID) {
        this->checkStructuralOperation();
        const auto typeIdOpt = this->_componentsRegistry.getTypeID<Component>();
        if (!typeIdOpt.has_value()) {
            throw exc::CGemsException("TypeId is not registered: {}", typeid(Component).name() );
        }
        if (!this->hasEntity(entityID)) {
            throw exc::CGemsException("Entity doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        const auto entityIt = this->_entityLocations.find(entityID._index);
        if (entityIt == this->_entityLocations.end()) {
            throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        archetype::CGemsECSArchetype* currentArchetype = entityIt->second._archetype;
        if (currentArchetype == nullptr) {
            throw exc::CGemsException("Entity doesn't have an archetype");
        }
        const archetype::ArchetypeEntityIndex currentIndex = entityIt->second._archetypeEntityIndex;
        if (currentIndex >= currentArchetype->getEntityCount() || currentArchetype->getEntity(currentIndex) != entityID._index) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        const registry::ComponentTypeID typeID = *typeIdOpt;
        if (std::ranges::binary_search(currentArchetype->getSignature(), typeID)) {
            auto* componentStorage = dynamic_cast<storage::CGemsComponentStorage<Component>*>(currentArchetype->getComponentStorage(typeID));
            if (componentStorage == nullptr) {
                throw exc::CGemsException("Incompatible component storage type");
            }
            return componentStorage->at(currentIndex);
        }
        auto signature = this->getArchetypeSignatureBasedOn<Component>(currentArchetype->getSignature());
        archetype::CGemsECSArchetype& newArchetype = this->_archetypesManager.getOrCreate(std::move(signature));
        auto* componentStorage = dynamic_cast<storage::CGemsComponentStorage<Component>*>(newArchetype.getComponentStorage(typeID));
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Incompatible component storage type");
        }
        const auto newIndex = this->migrateEntity(*currentArchetype, newArchetype, currentIndex);
        return componentStorage->at(newIndex);
    }

    template<registry::CGemsECSComponent Component>
    bool CGemsECSWorld::removeComponent(const entity::EntityID& entityID) {
        this->checkStructuralOperation();
        const auto typeIdOpt = this->_componentsRegistry.getTypeID<Component>();
        if (!typeIdOpt.has_value()) {
            throw exc::CGemsException("TypeId is not registered: {}", typeid(Component).name() );
        }
        if (!this->hasEntity(entityID)) {
            throw exc::CGemsException("Entity doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        const auto entityIt = this->_entityLocations.find(entityID._index);
        if (entityIt == this->_entityLocations.end()) {
            throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        archetype::CGemsECSArchetype* currentArchetype = entityIt->second._archetype;
        if (currentArchetype == nullptr) {
            throw exc::CGemsException("Entity doesn't have an archetype");
        }
        const archetype::ArchetypeEntityIndex currentIndex = entityIt->second._archetypeEntityIndex;
        if (currentIndex >= currentArchetype->getEntityCount() || currentArchetype->getEntity(currentIndex) != entityID._index) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        if (const registry::ComponentTypeID typeID = *typeIdOpt; !std::ranges::binary_search(currentArchetype->getSignature(), typeID)) {
            return false;
        }
        auto signature = this->getNewArchetypeSignatureWithoutComponents<Component>(currentArchetype->getSignature());
        archetype::CGemsECSArchetype& newArchetype = this->_archetypesManager.getOrCreate(std::move(signature));
        this->migrateEntity(*currentArchetype, newArchetype, currentIndex);
        return true;
    }

    template<registry::CGemsECSComponent Component>
    Component* CGemsECSWorld::getComponent(const entity::EntityID& entityID) {
        const auto typeIdOpt = this->_componentsRegistry.getTypeID<Component>();
        if (!typeIdOpt.has_value()) {
            throw exc::CGemsException("TypeId is not registered: {}", typeid(Component).name() );
        }
        if (!this->hasEntity(entityID)) {
            throw exc::CGemsException("Entity doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        const auto entityIt = this->_entityLocations.find(entityID._index);
        if (entityIt == this->_entityLocations.end()) {
            throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        archetype::CGemsECSArchetype* currentArchetype = entityIt->second._archetype;
        if (currentArchetype == nullptr) {
            throw exc::CGemsException("Entity doesn't have an archetype");
        }
        const archetype::ArchetypeEntityIndex currentIndex = entityIt->second._archetypeEntityIndex;
        if (currentIndex >= currentArchetype->getEntityCount() || currentArchetype->getEntity(currentIndex) != entityID._index) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        const registry::ComponentTypeID typeID = *typeIdOpt;
        if (!std::ranges::binary_search(currentArchetype->getSignature(), typeID)) {
            return nullptr;
        }
        auto* componentStorage = dynamic_cast<storage::CGemsComponentStorage<Component>*>(currentArchetype->getComponentStorage(typeID));
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Incompatible component storage type");
        }
        return &componentStorage->at(currentIndex);
    }

    template<registry::CGemsECSComponent Component>
    const Component* CGemsECSWorld::getComponent(const entity::EntityID& entityID) const {
        const auto typeIdOpt = this->_componentsRegistry.getTypeID<Component>();
        if (!typeIdOpt.has_value()) {
            throw exc::CGemsException("TypeId is not registered: {}", typeid(Component).name() );
        }
        if (!this->hasEntity(entityID)) {
            throw exc::CGemsException("Entity doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        const auto entityIt = this->_entityLocations.find(entityID._index);
        if (entityIt == this->_entityLocations.end()) {
            throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        const archetype::CGemsECSArchetype* currentArchetype = entityIt->second._archetype;
        if (currentArchetype == nullptr) {
            throw exc::CGemsException("Entity doesn't have an archetype");
        }
        const archetype::ArchetypeEntityIndex currentIndex = entityIt->second._archetypeEntityIndex;
        if (currentIndex >= currentArchetype->getEntityCount() || currentArchetype->getEntity(currentIndex) != entityID._index) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        const registry::ComponentTypeID typeID = *typeIdOpt;
        if (!std::ranges::binary_search(currentArchetype->getSignature(), typeID)) {
            return nullptr;
        }
        const auto* componentStorage = dynamic_cast<const storage::CGemsComponentStorage<Component>*>(currentArchetype->getComponentStorage(typeID));
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Incompatible component storage type");
        }
        return &componentStorage->at(currentIndex);
    }

    template<typename... Filters>
    query::CGemsECSQuery<Filters...>& CGemsECSWorld::query() {
        return this->_queryManager.query<Filters...>(this->_lockingCount);
    }

    template<registry::CGemsECSComponent... Components>
    requires registry::CGemsECSUniqueObjects<Components...>::value
    archetype::ArchetypeSignature CGemsECSWorld::getArchetypeSignatureBasedOn(archetype::ArchetypeSignature signature) {
        signature.reserve(sizeof...(Components));
        ([&] {
              const auto typeOpt = this->_componentsRegistry.getTypeID<Components>();
              if (typeOpt == std::nullopt) {
                  throw exc::CGemsException("TypeId is not registered {}", typeid(Components).name());
              }
              signature.push_back(*typeOpt);
        }(), ...);
        std::ranges::sort(signature);
        signature.erase(std::ranges::unique(signature).begin(), signature.end());
        return signature;
    }

    template<registry::CGemsECSComponent... Components>
    requires registry::CGemsECSUniqueObjects<Components...>::value
    archetype::ArchetypeSignature CGemsECSWorld::getNewArchetypeSignatureWithoutComponents(archetype::ArchetypeSignature signature) {
        archetype::ArchetypeSignature signatureExcluded {};
        signatureExcluded.reserve(sizeof...(Components));
        ([&] {
              const auto typeOpt = this->_componentsRegistry.getTypeID<Components>();
              if (typeOpt == std::nullopt) {
                  throw exc::CGemsException("TypeId is not registered {}", typeid(Components).name());
              }
              signatureExcluded.push_back(*typeOpt);
        }(), ...);
        archetype::ArchetypeSignature result {};
        std::ranges::sort(signature);
        std::ranges::sort(signatureExcluded);
        std::ranges::set_difference(signature, signatureExcluded, std::back_inserter(result));
        return result;
    }
}
