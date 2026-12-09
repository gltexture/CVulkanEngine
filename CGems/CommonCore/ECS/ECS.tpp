//
// Created by gltex on 03.12.2026.
//

#pragma once

#include <memory>

namespace cgems::ecs::archetype {
    template <typename T>
    ComponentTypeID CGemsArchetypesManager::getOrRegisterComponentTypeID() {
        const auto typeIndex = GET_TYPE_ID(T);
        if (const auto it = this->_componentTypes.find(typeIndex); it != this->_componentTypes.end()) {
            return it->second;
        }
        const ComponentTypeID componentId = this->_nextComponentID++;
        this->_componentTypes.emplace(typeIndex, componentId);
        this->_componentMeta.emplace(componentId,
            ComponentMeta{[] {
                    return std::make_unique<CGemsComponentStorage<T>>();
                }
            }
        );
        return componentId;
    }

    template<typename T>
    std::optional<ComponentTypeID> CGemsArchetypesManager::getComponentTypeID() const {
        const auto it = this->_componentTypes.find(GET_TYPE_ID(T));
        if (it == this->_componentTypes.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    template<typename... Components>
    requires Unique<Components...>
    ComponentProfile CGemsArchetypesManager::getProfileOrCreate() {
        ComponentProfile profile{};
        (
            profile.push_back(this->getOrRegisterComponentTypeID<Components>()), ...
        );
        std::ranges::sort(profile);
        return profile;
    }

    template<typename ... Components>
    requires Unique<Components...>
    std::vector<ComponentTypeID> CGemsArchetypesManager::getArrayAndRegisterTypes() {
         std::vector<ComponentTypeID> profile{};
        (
            profile.push_back(this->getOrRegisterComponentTypeID<Components>()), ...
        );
        return profile;
    }

    template<typename... Components>
    requires Unique<Components...>
    std::vector<ComponentTypeID> CGemsArchetypesManager::getArrayOfTypes() {
        std::vector<ComponentTypeID> profile{};
        (
            profile.push_back(this->getComponentTypeID<Components>()), ...
        );
        return profile;
    }

    template<typename... Components>
    requires Unique<Components...>
    ComponentProfile CGemsArchetypesManager::getProfileWithAddedOrCreate(const ComponentProfile& existing) {
        ComponentProfile newProfile{};
        std::ranges::set_union(existing, this->getProfileOrCreate<Components...>(), std::back_inserter(newProfile));
        return newProfile;
    }

    template<typename ... Components>
    requires Unique<Components...>
    ComponentProfile CGemsArchetypesManager::getProfileWithRemoved(const ComponentProfile& existing) const {
        ComponentProfile newProfile{};
        std::ranges::set_difference(existing, this->getProfile<Components...>(), std::back_inserter(newProfile));
        return newProfile;
    }

    template<typename ... Components>
    requires Unique<Components...>
    ComponentProfile CGemsArchetypesManager::getProfile() const {
        ComponentProfile profile{};
        (
            [&] {
                const auto t = this->getComponentTypeID<Components>();
                if (t != std::nullopt) {
                    profile.push_back(*t);
                }
            } (), ...
        );
        std::ranges::sort(profile);
        return profile;
    }

    template <typename... Components>
    requires Unique<Components...>
    IArchetype& CGemsArchetypesManager::getOrCreateArchetype() {
        const ComponentProfile profile = this->getProfileOrCreate<Components...>();
        return this->getOrCreateArchetype(profile);
    }


    template<typename... Components>
    requires Unique<Components...>
    std::vector<IArchetype*> CGemsArchetypesManager::getArchetypesWithAll() const {
        bool isValidProfile = true;
        const std::vector<IArchetype*>* ArchetypesToCheck{};
        (
        [&] {
            const auto typeId = this->getComponentTypeID<Components>();
            if (typeId == std::nullopt) {
                isValidProfile = false;
                return;
            }
            if (this->_componentArchetypes.contains(*typeId)) {
             const auto* t = &this->_componentArchetypes.at(*typeId);
             if (ArchetypesToCheck == nullptr || t->size() < ArchetypesToCheck->size()) {
                 ArchetypesToCheck = t;
             }
         }
        }(), ...);
        if (!isValidProfile || ArchetypesToCheck == nullptr) {
            return {};
        }
        const ComponentProfile requestedProfile = this->getProfile<Components...>();
        std::vector<IArchetype*> collection{};

        for (auto* archetype : *ArchetypesToCheck) {
            if (const auto& profile = archetype->getComponentProfile(); std::ranges::includes(profile, requestedProfile)) {
                collection.push_back(archetype);
            }
        }
        return collection;
    }

    template <typename... Components>
    requires Unique<Components...>
    std::vector<IArchetype*> CGemsArchetypesManager::getArchetypesWithAny() const {
        std::unordered_set<IArchetype*> archetypes{};
        (
            [&] {
                const auto id = this->getComponentTypeID<Components>();
                if (id == std::nullopt) {
                    return;
                }
                const auto it = this->_componentArchetypes.find(*id);
                if (it != this->_componentArchetypes.end()) {
                    archetypes.insert(it->second.begin(), it->second.end());
                }
            }(), ...
        );
        return {archetypes.begin(), archetypes.end()};
    }
}

namespace cgems::ecs {
    template<typename... Components>
    template<typename Func>
    void query::CGemsQuery<Components...>::each(Func&& fun) {
        if (this->_cachedVersion != this->_archetypesManager->cachedVersion()) {
            this->refresh();
        }
        const std::vector<ComponentTypeID> typesArray = this->_archetypesManager->getArrayOfTypes<Components...>();
        for (const ArchetypeData& t : this->_archetypesData) {
            for (IndexInArray i = 0; i < t._archetype->getSize(); i++) {
                [&]<std::size_t... Indices>(std::index_sequence<Indices...> ) {
                    std::invoke(fun, *static_cast<Components*>(t._storages[Indices]->getRaw(i))...
                );
                }(std::index_sequence_for<Components...>{});
            }
        }
    }

    template<typename... Components>
    requires Unique<Components...>
    query::CGemsQuery<Components...>& CGemsWorld::query() {
        const std::vector<ComponentTypeID> typesArray = this->_archetypesManager.getArrayAndRegisterTypes<Components...>();
        if (const auto it = this->_queryCache.find(typesArray); it != this->_queryCache.end()) {
            if (auto* query = static_cast<query::CGemsQuery<Components...>*>(it->second); query->_cachedVersion == this->_archetypesManager._cachedVersion) {
                return query;
            }
        }
        query::CGemsQuery<Components...> query {&this->_archetypesManager};
        for (const std::vector<archetype::IArchetype*> archetypes = this->_archetypesManager.getArchetypesWithAll<Components...>(); auto* t : archetypes) {
            query::ArchetypeData archetypeData {};
            archetypeData._archetype = t;
            for (const ComponentTypeID typeId : typesArray) {
                auto* storage = t->getStoragePtr(typeId);
                DEBUG::ASSERT(storage != nullptr, "Component storage not found!");
                archetypeData._storages.push_back(storage);
            }
            query._archetypesData.push_back(std::move(archetypeData));
        }
        query._cachedVersion = this->_archetypesManager._cachedVersion;
        auto [it, inserted] = this->_queryCache.insert_or_assign(typesArray, std::move(query));
        return it->second;
    }

    template<typename Component>
    Component* CGemsWorld::addComponent(const CGemsEntity& entity) {
        if (!this->isAlive(entity)) {
            return nullptr;
        }
        auto* oldArchetype = this->_entityLocations.at(entity._entityId)._archetype;
        const auto componentId = this->_archetypesManager.getOrRegisterComponentTypeID<Component>();
        if (oldArchetype->hasComponent(componentId)) {
            return static_cast<Component*>(oldArchetype->getComponentRaw(componentId, entity._entityId));
        }
        const ComponentProfile newProfile = this->_archetypesManager.getProfileWithAddedOrCreate<Component>(oldArchetype->getComponentProfile());
        archetype::IArchetype& newArchetype = this->_archetypesManager.getOrCreateArchetype(newProfile);
        newArchetype.addEntry(entity._entityId);
        newArchetype.migrateDataFrom(*oldArchetype, entity._entityId);
        oldArchetype->removeEntry(entity._entityId);
        this->_entityLocations.at(entity._entityId)._archetype = &newArchetype;
        return static_cast<Component*>(newArchetype.getComponentRaw(componentId, entity._entityId));
    }

    template <typename Component>
    bool CGemsWorld::removeComponent(const CGemsEntity& entity) {
        if (!this->isAlive(entity)) {
            return false;
        }
        auto* oldArchetype = this->_entityLocations.at(entity._entityId)._archetype;
        const auto componentId = this->_archetypesManager.getComponentTypeID<Component>();
        if (!componentId || !oldArchetype->hasComponent(*componentId)) {
            return false;
        }
        const ComponentProfile newProfile = this->_archetypesManager.getProfileWithRemoved<Component>(oldArchetype->getComponentProfile());
        auto& newArchetype = this->_archetypesManager.getOrCreateArchetype(newProfile);
        newArchetype.addEntry(entity._entityId);
        newArchetype.migrateDataFrom(*oldArchetype, entity._entityId);
        oldArchetype->removeEntry(entity._entityId);
        this->_entityLocations.at(entity._entityId)._archetype = &newArchetype;
        return true;
    }

    template<typename Component>
    Component* CGemsWorld::getComponent(const CGemsEntity& entity) {
        if (!this->isAlive(entity)) {
            log::error("Tried to get component of DEAD entity! Id: {}", entity._entityId);
            return nullptr;
        }
        const auto* archetype = this->_entityLocations.at(entity._entityId)._archetype;
        const auto componentId = this->_archetypesManager.getComponentTypeID<Component>();
        if (!componentId.has_value()) {
            return nullptr;
        }
        if (!archetype->hasComponent(*componentId)) {
            return nullptr;
        }
        return static_cast<Component*>(archetype->getComponentRaw(*componentId, entity._entityId));
    }

    template<typename Component>
    bool CGemsWorld::hasComponent(const CGemsEntity& entity) const {
        if (!this->isAlive(entity)) {
            log::error("Tried to check component of DEAD entity! Id: {}", entity._entityId);
            return false;
        }
        const auto componentId = this->_archetypesManager.getComponentTypeID<Component>();
        if (!componentId.has_value()) {
            return false;
        }
        return this->_entityLocations.at(entity._entityId)._archetype->hasComponent(*componentId);
    }
}
