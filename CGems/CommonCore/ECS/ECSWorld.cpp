//
// Created by ded on 12.12.2026.
//

#include "ECSWorld.h"

#include "ECSBuffer.h"
#include "ECSSerialization.h"
#include "CommonCore/Utility/Exceptions.h"

namespace cgems::ecs::world {
    entity::EntityID CGemsECSWorld::createEntity() {
        this->checkStructuralOperation();
        const entity::EntityID entityId = this->_entityManager.createEntity(this->_worldID);
        archetype::CGemsECSArchetype* archetype = nullptr;
        std::optional<archetype::ArchetypeEntityIndex> archetypeEntityIndex {};
        try {
            {
                this->checkFailurePoint(failure_point::AFTER_ENTITY_MANAGER_CREATE);
            }
            archetype = &this->_archetypesManager.getOrCreate(archetype::ArchetypeSignature{});
            archetypeEntityIndex = archetype->addEntity(entityId._index);
            {
                this->checkFailurePoint(failure_point::AFTER_ARCHETYPE_ADD);
            }
            const auto [it, inserted] = this->_entityLocations.emplace(entityId._index,
                                                                       ECSEntityLocation {
                                                                           ._archetype = archetype,
                                                                           ._archetypeEntityIndex = *archetypeEntityIndex
                                                                       }
            );
            {
                this->checkFailurePoint(failure_point::AFTER_ENTITY_LOCATION_INSERT);
            }
            if (!inserted) {
                throw exc::CGemsException("Entity location already exists in world {}, entityId: {}", this->_worldID, entityId._index);
            }
        } catch (...) {
            this->_entityLocations.erase(entityId._index);
            if (archetype != nullptr && archetypeEntityIndex != std::nullopt) {
                archetype->removeEntity(*archetypeEntityIndex);
            }
            this->_entityManager.reserveFreeIndex();
            this->_entityManager.removeEntity(entityId);
            throw;
        }
        return entityId;
    }

    bool CGemsECSWorld::destroyEntity(const entity::EntityID& entityID) {
        this->checkStructuralOperation();
        if (!this->hasEntity(entityID)) {
            return false;
        }
        const auto entityIt = this->_entityLocations.find(entityID._index);
        if (entityIt == this->_entityLocations.end()) {
            throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index );
        }
        archetype::CGemsECSArchetype* archetype = entityIt->second._archetype;
        const archetype::ArchetypeEntityIndex archetypeEntityIndex = entityIt->second._archetypeEntityIndex;
        if (archetype == nullptr || archetypeEntityIndex >= archetype->getEntityCount() || archetype->getEntity(archetypeEntityIndex) != entityID._index) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        const archetype::ArchetypeEntityIndex lastIndex = archetype->getEntityCount() - 1;
        auto movedIt = this->_entityLocations.end();
        if (archetypeEntityIndex != lastIndex) {
            const entity::EntityIndex movedEntity = archetype->getEntity(lastIndex);
            movedIt = this->_entityLocations.find(movedEntity);
            if (movedIt == this->_entityLocations.end()) {
                throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}",this->_worldID,movedEntity);
            }
            if (movedIt->second._archetype != archetype || movedIt->second._archetypeEntityIndex != lastIndex) {
                throw exc::CGemsException("Moved entity location is inconsistent");
            }
        }
        this->_entityManager.reserveFreeIndex();
        archetype->removeEntity(archetypeEntityIndex);
        this->_entityLocations.erase(entityIt);
        this->_entityManager.removeEntity(entityID);
        if (movedIt != this->_entityLocations.end()) {
            movedIt->second._archetypeEntityIndex = archetypeEntityIndex;
        }
        return true;
    }

    bool CGemsECSWorld::hasEntity(const entity::EntityID& entityID) const noexcept {
        if (entityID._worldId != this->_worldID) {
            return false;
        }
        return this->_entityManager.hasEntity(entityID);
    }

    void* CGemsECSWorld::addComponentByTypeID(const entity::EntityID& entityID, const registry::ComponentTypeID typeID) {
        this->checkStructuralOperation();
        if (const auto* meta = this->_componentsRegistry.getMetaByID(typeID); meta == nullptr) {
            throw exc::CGemsException("TypeId is not registered: {}", typeID);
        }
        if (!this->hasEntity(entityID)) {
            throw exc::CGemsException("Entity doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index);
        }
        const auto entityIt = this->_entityLocations.find(entityID._index);
        if (entityIt == this->_entityLocations.end()) {
            throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, entityID._index);
        }
        archetype::CGemsECSArchetype* currentArchetype = entityIt->second._archetype;
        if (currentArchetype == nullptr) {
            throw exc::CGemsException("Entity doesn't have an archetype");
        }
        const archetype::ArchetypeEntityIndex currentIndex = entityIt->second._archetypeEntityIndex;
        if (currentIndex >= currentArchetype->getEntityCount() || currentArchetype->getEntity(currentIndex) != entityID._index) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        const auto& currentSignature = currentArchetype->getSignature();
        if (std::ranges::binary_search(currentSignature, typeID)) {
            auto* componentStorage = currentArchetype->getComponentStorage(typeID);
            if (componentStorage == nullptr) {
                throw exc::CGemsException("Component storage doesn't exist, ComponentTypeID: {}", typeID);
            }
            return componentStorage->dataAt(currentIndex);
        }
        auto signature = currentSignature;
        const auto insertPosition = std::ranges::lower_bound(signature, typeID);
        signature.insert(insertPosition, typeID);
        archetype::CGemsECSArchetype& newArchetype = this->_archetypesManager.getOrCreate(std::move(signature));
        auto* componentStorage = newArchetype.getComponentStorage(typeID);
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Component storage doesn't exist in destination archetype, ComponentTypeID: {}", typeID);
        }
        const auto newIndex = this->migrateEntity(*currentArchetype, newArchetype, currentIndex);
        return componentStorage->dataAt(newIndex);
    }

    buffer::CGemsECSCommandBuffer CGemsECSWorld::createCommandBuffer() {
        return buffer::CGemsECSCommandBuffer {*this};
    }

    void CGemsECSWorld::serialize(binary::BinaryWriter& writer, const registry::ExceptionStrategy exceptionStrategy) const {
        registry::CGemsECSWorldSerializer::serialize(*this, writer, exceptionStrategy);
    }

    void CGemsECSWorld::deserialize(binary::BinaryReader& reader, const registry::ExceptionStrategy exceptionStrategy) {
        registry::CGemsECSWorldSerializer::deserialize(*this, reader, exceptionStrategy);
    }

    archetype::ArchetypeEntityIndex CGemsECSWorld::migrateEntity(archetype::CGemsECSArchetype& source, archetype::CGemsECSArchetype& destination, const archetype::ArchetypeEntityIndex sourceIndex) {
        using ComponentStoragePair = std::pair<storage::IComponentStorage*, storage::IComponentStorage*>; //src + dst
        if (&source == &destination) {
            throw exc::CGemsException("Cannot migrate entity to the same archetype");
        }
        if (sourceIndex >= source.getEntityCount()) {
            throw exc::CGemsException("Source archetype entity index is out of bounds");
        }
        const entity::EntityIndex sourceEntityIndex = source.getEntity(sourceIndex);
        const auto sourceIt = this->_entityLocations.find(sourceEntityIndex);
        if (sourceIt == this->_entityLocations.end()) {
            throw exc::CGemsException( "Entity location doesn't exist in world {}, entityId: {}", this->_worldID, sourceEntityIndex );
        }
        if (sourceIt->second._archetype != &source || sourceIt->second._archetypeEntityIndex != sourceIndex) {
            throw exc::CGemsException("Entity location is inconsistent");
        }
        const archetype::ArchetypeEntityIndex lastIndex = source.getEntityCount() - 1;
        auto movedIt = this->_entityLocations.end();
        if (sourceIndex != lastIndex) {
            const entity::EntityIndex movedEntity = source.getEntity(lastIndex);
            movedIt = this->_entityLocations.find(movedEntity);
            if (movedIt == this->_entityLocations.end()) {
                throw exc::CGemsException("Entity location doesn't exist in world {}, entityId: {}", this->_worldID, movedEntity );
            }
            if (movedIt->second._archetype != &source || movedIt->second._archetypeEntityIndex != lastIndex) {
                throw exc::CGemsException("Moved entity location is inconsistent");
            }
        }

        std::vector<ComponentStoragePair> sharedStorages;
        sharedStorages.reserve(source.getSignature().size());

        for (const registry::ComponentTypeID componentTypeID : source.getSignature()) {
            storage::IComponentStorage* sourceStorage = source.getComponentStorage(componentTypeID);
            if (sourceStorage == nullptr) {
                throw exc::CGemsException("Source component storage does not exist");
            }
            if (storage::IComponentStorage* destinationStorage = destination.getComponentStorage(componentTypeID); destinationStorage != nullptr) {
                sharedStorages.emplace_back(sourceStorage, destinationStorage);
            }
        }

        const archetype::ArchetypeEntityIndex destinationIndex = destination.addEntity(sourceEntityIndex);
        try {
            this->checkFailurePoint(failure_point::AFTER_DESTINATION_ADD);
            for (const auto& [sourceStorage, destinationStorage] : sharedStorages) {
                destinationStorage->validateReplacementFrom(*sourceStorage, sourceIndex);
            }
            this->checkFailurePoint(failure_point::AFTER_DESTINATION_VALIDATION);
            for (const auto& [sourceStorage, destinationStorage] : sharedStorages) {
                destinationStorage->replaceBackFrom(*sourceStorage, sourceIndex);
            }
        } catch (...) {
            destination.removeEntity(destinationIndex);
            throw;
        }
        if (const archetype::MovedEntityData movedEntityData = source.removeEntity(sourceIndex); movedEntityData.has_value()) {
            movedIt->second._archetypeEntityIndex = movedEntityData->second;
        }
        sourceIt->second._archetype = &destination;
        sourceIt->second._archetypeEntityIndex = destinationIndex;
        return destinationIndex;
    }

    std::unique_ptr<CGemsECSWorld> CGemsECSWorldsFactory::createWorld() {
        std::lock_guard lock(_mutex);
        if (_nextWorldID > std::numeric_limits<WorldID>::max()) {
            throw exc::CGemsException("WorldID capacity exceeded");
        }
        const auto worldID = _nextWorldID;
        auto world = std::unique_ptr<CGemsECSWorld>(new CGemsECSWorld(worldID));
        ++_nextWorldID;
        return world;
    }
}
