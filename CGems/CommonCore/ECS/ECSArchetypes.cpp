//
// Created by ded on 11.12.2026.
//

#include "ECSArchetypes.h"

#include <ranges>

#include "ECSEntity.h"
#include "ECSRegistry.h"
#include "ECSStorage.h"

#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/Logging.inl"

namespace cgems::ecs::archetype {
    std::size_t CGemsECSArchetype::getEntityCount() const noexcept {
        return this->_entities.size();
    }

    bool CGemsECSArchetype::isEmpty() const noexcept {
        return this->_entities.empty();
    }

    ArchetypeEntityIndex CGemsECSArchetype::addEntity(const entity::EntityIndex entity) {
        const ArchetypeEntityIndex index = this->_entities.size();
        std::vector<storage::IComponentStorage*> addedStorages;
        addedStorages.reserve(this->_storages.size());
        try {
            for (auto& componentStorage : this->_storages) {
                if (componentStorage == nullptr) {
                    continue;
                }
                componentStorage->emplaceDefault();
                addedStorages.emplace_back(componentStorage.get());
            }
            this->checkFailurePoint(failure_point::BEFORE_ENTITY_INSERT);
            this->_entities.push_back(entity);
        }
        catch (...) {
            for (const auto& addedStorage : std::views::reverse(addedStorages)) {
                addedStorage->eraseSwap(index);
            }
            throw;
        }
        return index;
    }

    MovedEntityData CGemsECSArchetype::removeEntity(const ArchetypeEntityIndex index) noexcept {
        if (index >= this->_entities.size()) {
            return std::nullopt;
        }
        MovedEntityData movedEntityData {};
        if (const ArchetypeEntityIndex lastIndex = this->_entities.size() - 1; index != lastIndex) {
            const entity::EntityIndex lastEntity = this->_entities.back();
            this->_entities[index] = lastEntity;
            movedEntityData = {lastEntity, index};
        }
        this->_entities.pop_back();
        for (auto& componentStorage : this->_storages) {
            if (componentStorage) {
                componentStorage->eraseSwap(index);
            }
        }
        return movedEntityData;
    }

    void CGemsECSArchetype::addComponentStorage(const registry::ComponentTypeID typeID, std::unique_ptr<storage::IComponentStorage> componentStorage) {
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Component storage cannot be null");
        }
        if (typeID >= this->_storages.size()) {
            this->_storages.resize(static_cast<std::size_t>(typeID) + 1);
        }
        if (this->_storages[typeID]) {
            log::error("Tried to register component storage, that already exists! typeID: {}", typeID);
            return;
        }
        this->_storages[typeID] = std::move(componentStorage);
    }

    entity::EntityIndex CGemsECSArchetype::getEntity(const ArchetypeEntityIndex index) const {
        return this->_entities.at(index);
    }

    bool CGemsECSArchetype::containsComponent(const registry::ComponentTypeID typeID) const noexcept {
        return typeID < this->_storages.size() && this->_storages[typeID] != nullptr;
    }

    storage::IComponentStorage* CGemsECSArchetype::getComponentStorage(const registry::ComponentTypeID typeID) noexcept {
        return typeID < this->_storages.size() ? this->_storages[typeID].get() : nullptr;
    }

    const storage::IComponentStorage* CGemsECSArchetype::getComponentStorage(const registry::ComponentTypeID typeID) const noexcept {
        return typeID < this->_storages.size() ? this->_storages[typeID].get() : nullptr;
    }

    void CGemsECSArchetype::reserve(const std::size_t capacity) {
        this->_entities.reserve(capacity);
        for (auto& componentStorage : this->_storages) {
            if (componentStorage) {
                componentStorage->reserve(capacity);
            }
        }
    }

    CGemsECSArchetype& CGemsECSArchetypesManager::getOrCreate(ArchetypeSignature signature) {
        if (const auto it = this->_archetypes.find(signature); it != this->_archetypes.end()) {
            return *it->second;
        }
        auto archetype = std::make_unique<CGemsECSArchetype>(std::move(signature));
        for (const registry::ComponentTypeID typeID : archetype->getSignature()) {
            const registry::ComponentMeta* componentMeta = this->_componentsRegistry.getMetaByID(typeID);
            if (componentMeta == nullptr) {
                throw exc::CGemsException("ComponentMeta is not registered. TypeID: {}", typeID);
            }
            auto componentStorage = componentMeta->_createStorage();
            if (componentStorage == nullptr) {
                throw exc::CGemsException("Failed to create component storage. TypeID: {}", typeID);
            }
            archetype->addComponentStorage(typeID, std::move(componentStorage));
        }
        const auto& signatureRef = archetype->getSignature();
        std::vector<registry::ComponentTypeID> createdComponentLists;
        std::vector<registry::ComponentTypeID> createdGenerations;
        createdComponentLists.reserve(signatureRef.size());
        createdGenerations.reserve(signatureRef.size());
        decltype(this->_archetypes.begin()) archetypeIt;
        try {
            for (const registry::ComponentTypeID typeID : signatureRef) {
                auto [componentIt, componentInserted] = this->_componentArchetypes.try_emplace(typeID);
                if (componentInserted) {
                    createdComponentLists.push_back(typeID);
                }
                componentIt->second.reserve(componentIt->second.size() + 1);
                if (auto [generationIt, generationInserted] = this->_componentGenerations.try_emplace(typeID, 0); generationInserted) {
                    createdGenerations.push_back(typeID);
                }
            }
            auto [it, inserted] = this->_archetypes.try_emplace(signatureRef, std::move(archetype));
            if (!inserted) {
                for (const auto typeID : createdComponentLists) {
                    this->_componentArchetypes.erase(typeID);
                }
                for (const auto typeID : createdGenerations) {
                    this->_componentGenerations.erase(typeID);
                }
                return *it->second;
            }
            archetypeIt = it;
        } catch (...) {
            for (const auto typeID : createdComponentLists) {
                this->_componentArchetypes.erase(typeID);
            }
            for (const auto typeID : createdGenerations) {
                this->_componentGenerations.erase(typeID);
            }
            throw;
        }

        CGemsECSArchetype* const archetypePtr = archetypeIt->second.get();
        for (const registry::ComponentTypeID typeID : signatureRef) {
            this->_componentArchetypes.at(typeID).push_back(archetypePtr);
            ++this->_componentGenerations.at(typeID);
        }
        ++this->_generation;
        return *archetypePtr;
    }

    CGemsECSArchetype* CGemsECSArchetypesManager::find(const ArchetypeSignature& signature) noexcept {
        const auto it = this->_archetypes.find(signature);
        if (it == this->_archetypes.end()) {
            return nullptr;
        }
        return it->second.get();
    }

    std::size_t CGemsECSArchetypesManager::getArchetypeCount() const noexcept {
        return this->_archetypes.size();
    }
}
