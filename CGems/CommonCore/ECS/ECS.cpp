//
// Created by gltex on 03.12.2026.
//

#include "ECS.h"

#include "CommonCore/Utility/Debug.h"

namespace cgems::ecs::archetype {
    void CGemsArchetype::addComponentStorage(ComponentTypeID componentId, std::unique_ptr<IComponentStorage> storage) {
        DEBUG::ASSERT(storage != nullptr, "Component storage cannot be null");
        DEBUG::ASSERT(!this->_components.contains(componentId), "Component storage already exists: {}", componentId);
        this->_components.emplace(componentId, std::move(storage));
    }

    void CGemsArchetype::addEntry(const EntityID& entityId) {
        DEBUG::ASSERT(!this->_entityIndexes.contains(entityId), "Entity already exists in archetype: {}", entityId);
        const IndexInArray index = this->_entities.size();
        for (const auto& storage: this->_components | std::views::values) {
            storage->pushDefault();
        }
        this->_entities.push_back(entityId);
        this->_entityIndexes.emplace(entityId, index);
    }

    void CGemsArchetype::removeEntry(const EntityID& entityId) {
        this->swapAndPop(entityId);
    }

    const void* CGemsArchetype::getComponentRaw(const ComponentTypeID componentId, const EntityID entityId) const {
        const auto entityIt = this->_entityIndexes.find(entityId);
        if (entityIt == this->_entityIndexes.end()) {
            return nullptr;
        }
        const auto componentIt = this->_components.find(componentId);
        if (componentIt == this->_components.end()) {
            return nullptr;
        }
        return componentIt->second->getRaw(entityIt->second);
    }

    void CGemsArchetype::migrateDataFrom(const IArchetype& oldArchetype, const EntityID entityId) {
        const auto index = this->_entityIndexes.at(entityId);
        for (ComponentTypeID componentId : this->_profile) {
            auto* destination = this->_components.at(componentId).get();
            if (oldArchetype.hasComponent(componentId)) {
                destination->setRaw(index, oldArchetype.getComponentRaw(componentId, entityId));
            }
        }
    }

    bool CGemsArchetype::hasComponent(const ComponentTypeID componentId) const {
        return this->_components.contains(componentId);
    }

    void CGemsArchetype::swapAndPop(const EntityID entityId) {
        const IndexInArray index = this->_entityIndexes.at(entityId);
        const IndexInArray lastIndex = this->_entities.size() - 1;
        const EntityID lastEntity = this->_entities.back();
        if (index != lastIndex) {
            this->_entities[index] = lastEntity;
            this->_entityIndexes.at(lastEntity) = index;
        }
        this->_entities.pop_back();
        for (const auto& storage: this->_components | std::views::values) {
            storage->removeSwap(index);
        }
        this->_entityIndexes.erase(entityId);
    }

    // ---------------------------------------------------------------------------

    IArchetype& CGemsArchetypesManager::getOrCreateArchetype(const ComponentProfile& profile) {
        ComponentProfile normalizedProfile = profile;
        std::ranges::sort(normalizedProfile);
        if (std::ranges::adjacent_find(normalizedProfile) != normalizedProfile.end()) {
            throw std::invalid_argument("Duplicate component IDs in profile");
        }
        if (const auto it = this->_archetypesMap.find(normalizedProfile); it != this->_archetypesMap.end()) {
            return *it->second;
        }
        auto archetype = std::make_unique<CGemsArchetype>(normalizedProfile);
        auto* archetypePtr = archetype.get();
        for (const ComponentTypeID componentTypeId : normalizedProfile) {
            const auto metaIt = this->_componentMeta.find(componentTypeId);
            DEBUG::ASSERT(metaIt != _componentMeta.end(), "Unknown component type ID: {}", componentTypeId);
            archetypePtr->addComponentStorage(componentTypeId, metaIt->second.createStorage());
        }
        this->_archetypesMap.emplace(normalizedProfile, std::move(archetype));
        this->_cachedVersion++;
        for (const ComponentTypeID componentTypeId : normalizedProfile) {
            this->_componentArchetypes[componentTypeId].push_back(archetypePtr);
        }
        return *archetypePtr;
    }

    IArchetype* CGemsArchetypesManager::getArchetypeWithExact(const ComponentProfile& profile) const {
        //ComponentProfile normalizedProfile = profile;
        //std::ranges::sort(normalizedProfile);
        //if (std::ranges::adjacent_find(normalizedProfile) != normalizedProfile.end()) {
        //    throw std::invalid_argument("Duplicate component IDs in profile");
        //}
        const auto it = this->_archetypesMap.find(profile);
        if (it == this->_archetypesMap.end()) {
            return nullptr;
        }
        return it->second.get();
    }
}

namespace cgems::ecs {
    template<typename... Components>
    void query::CGemsQuery<Components...>::refresh() {
        this->_archetypesData.clear();
        const std::vector<ComponentTypeID> typesArray = this->_archetypesManager->getArrayOfTypes<Components...>();
        for (const std::vector<archetype::IArchetype*> archetypes = this->_archetypesManager->getArchetypesWithAll<Components...>(); auto* t : archetypes) {
            ArchetypeData archetypeData {};
            archetypeData._archetype = t;
            for (const ComponentTypeID typeId : typesArray) {
                auto* storage = t->getStoragePtr(typeId);
                DEBUG::ASSERT(storage != nullptr, "Component storage not found!");
                archetypeData._storages.push_back(storage);
            }
            this->_archetypesData.push_back(std::move(archetypeData));
        }
        this->_cachedVersion = this->_archetypesManager->cachedVersion();
    }

    CGemsEntity CGemsWorld::createEntity() {
        const EntityID entityId = this->_globalEntityCounter++;
        auto& archetype = this->_archetypesManager.getOrCreateArchetype<>();
        archetype.addEntry(entityId);
        this->_entityLocations.emplace(entityId, EntityLocation{&archetype});
        return CGemsEntity{entityId};
    }

    void CGemsWorld::destroyEntity(const CGemsEntity& entity) {
        if (!this->isAlive(entity)) {
            log::error("Tried to destroy DEAD entity! Id: {}", entity._entityId);
            return;
        }
        auto* archetype = (this->_entityLocations.at(entity._entityId)._archetype);
        archetype->removeEntry(entity._entityId);
        this->_entityLocations.erase(entity._entityId);
    }

    bool CGemsWorld::isAlive(const CGemsEntity& entity) const {
        return this->_entityLocations.contains(entity._entityId);
    }
}
