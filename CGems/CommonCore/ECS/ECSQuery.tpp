//
// Created by ded on 14.12.2026.
//

#pragma once

#include <algorithm>

#include "ECSRegistry.h"

namespace cgems::ecs::query {
    template<ECSQueryFilter... Filters>
    CGemsQueryDescriptor CGemsQueryDescriptorBuilder::build() {
        CGemsQueryDescriptor descriptor;
        (this->appendFilter<Filters>(descriptor), ...);
        this->normalize(descriptor);
        this->validate(descriptor);
        return descriptor;
    }

    template<registry::CGemsECSComponent Component>
    registry::ComponentTypeID CGemsQueryDescriptorBuilder::getTypeID() const {
        const auto typeID = this->_componentsRegistry.getTypeID<Component>();
        if (!typeID.has_value()) {
            throw exc::CGemsException("Component type is not registered: {}", typeid(Component).name() );
        }

        return *typeID;
    }

    template<typename ... Components>
    void CGemsQueryDescriptorBuilder::appendAnyOf(CGemsQueryDescriptor& descriptor, std::tuple<Components...>) {
        std::vector<registry::ComponentTypeID> group;
        group.reserve(sizeof...(Components));
        (group.push_back(this->getTypeID<Components>()), ...);
        descriptor._anyOf.push_back(std::move(group));
    }

    template<typename Filter>
    void CGemsQueryDescriptorBuilder::appendFilter(CGemsQueryDescriptor& descriptor) {
        constexpr auto kind = QueryFilterTraits<Filter>::Kind;

        if constexpr (kind == QueryFilterKind::Required) {
            using Component = typename QueryFilterTraits<Filter>::ComponentType;
            descriptor._required.push_back(this->getTypeID<Component>());
        } else if constexpr (kind == QueryFilterKind::Excluded) {
            using Component = typename QueryFilterTraits<Filter>::ComponentType;
            descriptor._excluded.push_back(this->getTypeID<Component>());
        } else if constexpr (kind == QueryFilterKind::Read) {
            using Component = typename QueryFilterTraits<Filter>::ComponentType;
            const auto typeID = this->getTypeID<Component>();
            descriptor._required.push_back(typeID);
            descriptor._access.push_back({typeID, QueryAccessMode::Read});
        } else if constexpr (kind == QueryFilterKind::Write) {
            using Component = typename QueryFilterTraits<Filter>::ComponentType;
            const auto typeID = this->getTypeID<Component>();
            descriptor._required.push_back(typeID);
            descriptor._access.push_back({typeID, QueryAccessMode::Write});
        } else if constexpr (kind == QueryFilterKind::AnyOf) {
            using ComponentsTypes = typename QueryFilterTraits<Filter>::ComponentsTypes;
            this->appendAnyOf(descriptor, ComponentsTypes{});
        }
    }

    template<typename ReadTypes, typename WriteTypes>
    template<registry::CGemsECSComponent Component> requires ECSComponentContainsInCheck<Component, ReadTypes>::value
    const Component& CGemsECSQueryContext<ReadTypes, WriteTypes>::read() {
        auto typeId = this->_componentsRegistry.getTypeID<Component>();
        if (typeId == std::nullopt) {
            throw exc::CGemsException("TypeId is not registered {}", typeid(Component).name());
        }
        const storage::IComponentStorage* componentStorageRaw = this->_archetype->getComponentStorage(*typeId);
        const auto* componentStorage = dynamic_cast<const storage::CGemsComponentStorage<Component>*>(componentStorageRaw);
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Incompatible component storage type");
        }
        return componentStorage->at(this->_entityIndex);
    }

    template<typename ReadTypes, typename WriteTypes>
    template<registry::CGemsECSComponent Component> requires ECSComponentContainsInCheck<Component, WriteTypes>::value
    Component& CGemsECSQueryContext<ReadTypes, WriteTypes>::write() {
        auto typeId = this->_componentsRegistry.getTypeID<Component>();
        if (typeId == std::nullopt) {
            throw exc::CGemsException("TypeId is not registered {}", typeid(Component).name());
        }
        storage::IComponentStorage* componentStorageRaw = this->_archetype->getComponentStorage(*typeId);
        auto* componentStorage = dynamic_cast<storage::CGemsComponentStorage<Component>*>(componentStorageRaw);
        if (componentStorage == nullptr) {
            throw exc::CGemsException("Incompatible component storage type");
        }
        return componentStorage->at(this->_entityIndex);
    }

    template<ECSQueryFilter... Filters>
    template<typename Function>
    void CGemsECSQuery<Filters...>::forEach(Function&& function) {
        ECSOperationGuard guard(this->_lockingCount);
        using ReadTypes = typename QueryAccessTypes<QueryAccessKind::Read, Filters...>::Type;
        using WriteTypes = typename QueryAccessTypes<QueryAccessKind::Write, Filters...>::Type;
        using Context = CGemsECSQueryContext<ReadTypes, WriteTypes>;
        for (auto* archetype : this->_archetypes) {
            for (std::size_t i = 0; i < archetype->getEntityCount(); ++i) {
                Context context{this->_componentsRegistry, archetype, i};
                std::invoke(function, context);
            }
        }
    }

    template<ECSQueryFilter... Filters>
    CGemsECSQuery<Filters...>& CGemsECSQueryManager::query(uint32_t& lockingCount) {
        static auto hasIntersection = [](const auto& lhs, const auto& rhs) {
            auto itL = lhs.begin();
            auto itR = rhs.begin();

            while (itL != lhs.end() && itR != rhs.end()) {
                if (*itL < *itR) {
                    ++itL;
                } else if (*itR < *itL) {
                    ++itR;
                } else {
                    return true;
                }
            }

            return false;
        };
        QueryGeneration generation {};
        auto registerGeneration = [&](const auto& typeIds) {
            for (auto typeID : typeIds) {
                generation._componentsGeneration.emplace(typeID, this->_archetypesManager.getComponentGeneration(typeID));
            }
        };

        auto descriptor = CGemsQueryDescriptorBuilder(this->_componentsRegistry).build<Filters...>();
        const CGemsQueryCacheKey key{descriptor,typeid(CGemsECSQuery<Filters...>)};
        if (const auto existingQueryIt = this->_cache.find(key); existingQueryIt != this->_cache.end()) {
            if (const auto& query = existingQueryIt->second; !this->shouldBeInvalidated<Filters...>(*query)) {
                auto* result = dynamic_cast<CGemsECSQuery<Filters...>*>(query.get());
                if (result == nullptr) {
                    throw exc::CGemsException("Incompatible query type");
                }
                return *result;
            }
        }
        using GeneratedTypes = QueryGetTypesForGenerationCheck<Filters...>;
        using TypesExcluded = typename QueryDeduplicateGroupOfTypes<typename GeneratedTypes::TypesExcluded>::Type;
        using TypesRequired = typename QueryDeduplicateGroupOfTypes<typename GeneratedTypes::TypesRequired>::Type;
        using TypesAny = typename QueryDeduplicateGroups<typename GeneratedTypes::TypesAny>::Type;

        auto requiredComponentTypes = this->getComponentTypeIDs(TypesRequired{});
        auto excludedComponentTypes = this->getComponentTypeIDs(TypesExcluded{});
        registerGeneration(requiredComponentTypes);
        registerGeneration(excludedComponentTypes);

        std::vector<archetype::CGemsECSArchetype*> result {};
        std::vector<std::vector<registry::ComponentTypeID>> anyOfComponentTypes;
        std::apply([&]<typename... Groups>(const Groups&... groups) {
            ([&] {
                auto typeIds = this->getComponentTypeIDs(groups);
                registerGeneration(typeIds);
                anyOfComponentTypes.emplace_back(std::move(typeIds));
            }(), ...);
        }, TypesAny{});
        for (const auto& [fst, snd] : this->_archetypesManager.archetypes()) {
            if (!std::ranges::includes(fst, requiredComponentTypes)) {
                continue;
            }
            if (hasIntersection(fst, excludedComponentTypes)) {
                continue;
            }
            bool invalid {false};
            for (const auto& group : anyOfComponentTypes) {
                if (!hasIntersection(fst, group)) {
                    invalid = true;
                    break;
                }
            }
            if (!invalid) {
                result.emplace_back(snd.get());
            }
        }
        auto cgemsQuery = std::make_unique<CGemsECSQuery<Filters...>>(std::move(result), this->_componentsRegistry, lockingCount);
        generation._archetypesGeneration = this->_archetypesManager.generation();
        cgemsQuery->_generation = std::move(generation);
        auto& cachedQuery = this->_cache.insert_or_assign(key, std::move(cgemsQuery)).first->second;
        return *static_cast<CGemsECSQuery<Filters...>*>(cachedQuery.get());
    }

    template<typename... AccessTypes>
    std::vector<registry::ComponentTypeID>
    CGemsECSQueryManager::getComponentTypeIDs(const std::tuple<AccessTypes...>&) const {
        std::vector<registry::ComponentTypeID> result;
        result.reserve(sizeof...(AccessTypes));
        ([&]<typename T>() {
                const auto typeID = this->_componentsRegistry.getTypeID<QueryComponentType<T>>();
                if (!typeID.has_value()) {
                    throw exc::CGemsException("Component type '{}' is not registered.", typeid(QueryComponentType<T>).name());
                }
                result.push_back(*typeID);
            }. template operator()<AccessTypes>(), ...);
        std::ranges::sort(result);
        return result;
    }

    template<ECSQueryFilter... Filters>
    bool CGemsECSQueryManager::shouldBeInvalidated(ICGemsQuery& query) {
        using GeneratedTypes = QueryGetTypesForGenerationCheck<Filters...>;
        using TypesRequired = typename QueryDeduplicateGroupOfTypes<typename GeneratedTypes::TypesRequired>::Type;
        using TypesAny = typename QueryDeduplicateGroups<typename GeneratedTypes::TypesAny>::Type;
        const auto& [_componentsGeneration, _archetypesGeneration] = query._generation;
        if constexpr (std::tuple_size_v<TypesRequired> > 0) {
            for (auto componentTypes = this->getComponentTypeIDs(TypesRequired{}); auto typeID : componentTypes) {
                const auto it = _componentsGeneration.find(typeID);
                if (it == _componentsGeneration.end() || it->second != this->_archetypesManager.getComponentGeneration(typeID)) {
                    return true;
                }
            }
            //return false;
        }
        if constexpr (std::tuple_size_v<TypesAny> > 0) {
            bool invalidated = false;
            std::apply([&]<typename... Groups>(const Groups&... groups) {
            ([&] {
                if (invalidated) {
                    return;
                }
                for (auto componentTypes = this->getComponentTypeIDs(groups); registry::ComponentTypeID typeID : componentTypes) {
                    if (const auto it = _componentsGeneration.find(typeID); it == _componentsGeneration.end() || it->second != this->_archetypesManager.getComponentGeneration(typeID)) {
                        invalidated = true;
                        break;
                    }
                }
            }(), ...);
        }, TypesAny{});
            if (invalidated) {
                return true;
            }
        }
        if constexpr (std::tuple_size_v<TypesRequired> <= 0 && std::tuple_size_v<TypesAny> <= 0) {
            return _archetypesGeneration != this->_archetypesManager.generation();
        }
        return false;
    }
}
