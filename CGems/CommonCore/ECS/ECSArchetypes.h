//
// Created by ded on 11.12.2026.
//
#pragma once

#include <utility>
#include <vector>

#include "ECSComponent.h"
#include "ECSEntity.h"
#include "ECSStorage.h"
#include "ECSTestFailurePoints.h"

namespace cgems::ecs::registry {
    class CGemsComponentsRegistry;
}

namespace cgems::ecs::query {
    template<typename ReadTypes, typename WriteTypes>
    class CGemsECSQueryContext;
}

namespace cgems::ecs::world {
    class CGemsECSWorld;
}

namespace cgems::ecs::archetype {
    using ArchetypeEntityIndex = std::size_t;

    using ArchetypeSignature = std::vector<registry::ComponentTypeID>;
    using MovedEntityData = std::optional<std::pair<entity::EntityIndex, ArchetypeEntityIndex>>;

    struct ArchetypeSignatureHash {
        std::size_t operator()(const ArchetypeSignature& profile) const {
            std::size_t seed = 0;
            for (const auto id : profile) {
                seed ^= std::hash<registry::ComponentTypeID>{}(id) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            }
            return seed;
        }
    };

    class CGemsArchetype {
    public:
        explicit CGemsArchetype(ArchetypeSignature signature)
            : _signature(std::move(signature)) {}
        ~CGemsArchetype() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsArchetype);

        [[nodiscard]] std::size_t getEntityCount() const noexcept;
        [[nodiscard]] bool isEmpty() const noexcept;

        ArchetypeEntityIndex addEntity(entity::EntityIndex entity);
        MovedEntityData removeEntity(ArchetypeEntityIndex index) noexcept;

        void addComponentStorage(registry::ComponentTypeID typeID, std::unique_ptr<storage::IComponentStorage> componentStorage);

        [[nodiscard]] entity::EntityIndex getEntity(ArchetypeEntityIndex index) const;

        [[nodiscard]] bool containsComponent(registry::ComponentTypeID typeID) const noexcept;

        [[nodiscard]] storage::IComponentStorage* getComponentStorage(registry::ComponentTypeID typeID) noexcept;

        [[nodiscard]] const storage::IComponentStorage* getComponentStorage(registry::ComponentTypeID typeID) const noexcept;

        void reserve(std::size_t capacity);

        [[nodiscard]] const ArchetypeSignature& getSignature() const {
            return _signature;
        }

#ifdef CGEMS_BUILD_TESTS
        ECSAutoTestFailurePoint _failurePoint{0};
#endif

        void checkFailurePoint(const ECSAutoTestFailurePoint point) {
#ifdef CGEMS_BUILD_TESTS
            if (this->_failurePoint == point) {
                this->_failurePoint = 0;
                throw exc::CGemsException("Injected ECS failure");
            }
#endif
        }

    private:
#ifdef CGEMS_BUILD_TESTS
        friend class ECSArchetypeExceptionTests;
        friend class world::ECSWorldExceptionTest;
#endif

        template<typename ReadTypes, typename WriteTypes>
        friend class query::CGemsECSQueryContext;

        ArchetypeSignature _signature;
        std::vector<std::unique_ptr<storage::IComponentStorage>> _storages;
        std::vector<entity::EntityIndex> _entities;
    };

    class CGemsArchetypesManager {
    public:
        explicit CGemsArchetypesManager(const registry::CGemsComponentsRegistry& componentsRegistry)
            : _componentsRegistry(componentsRegistry) {};
        ~CGemsArchetypesManager() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsArchetypesManager);

        CGemsArchetype& getOrCreate(ArchetypeSignature signature);

        [[nodiscard]] CGemsArchetype* find(const ArchetypeSignature& signature) noexcept;

        [[nodiscard]] std::size_t getArchetypeCount() const noexcept;

        [[nodiscard]] const std::unordered_map<registry::ComponentTypeID, std::vector<CGemsArchetype*>>& componentArchetypes() const {
            return _componentArchetypes;
        }

        [[nodiscard]] const std::unordered_map<registry::ComponentTypeID, uint64_t>& componentGenerations() const {
            return _componentGenerations;
        }

        [[nodiscard]] const std::unordered_map<ArchetypeSignature, std::unique_ptr<CGemsArchetype>, ArchetypeSignatureHash>& archetypes() const {
            return _archetypes;
        }

        [[nodiscard]] uint64_t getComponentGeneration(const registry::ComponentTypeID typeID) const noexcept {
            const auto it = this->_componentGenerations.find(typeID);
            return it != this->_componentGenerations.end() ? it->second : 0;
        }

        [[nodiscard]] uint64_t generation() const {
            return _generation;
        }

    private:
#ifdef CGEMS_BUILD_TESTS
        friend class world::ECSWorldExceptionTest;
#endif

        const registry::CGemsComponentsRegistry& _componentsRegistry;
        std::unordered_map<ArchetypeSignature, std::unique_ptr<CGemsArchetype>, ArchetypeSignatureHash> _archetypes;

        std::unordered_map<registry::ComponentTypeID, std::vector<CGemsArchetype*>> _componentArchetypes;
        std::unordered_map<registry::ComponentTypeID, uint64_t> _componentGenerations;
        uint64_t _generation {0};
    };
}
