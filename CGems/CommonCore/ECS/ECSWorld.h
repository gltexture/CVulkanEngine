//
// Created by ded on 12.12.2026.
//
#pragma once

#include "ECSArchetypes.h"
#include "ECSBuffer.h"
#include "ECSComponent.h"
#include "ECSQuery.h"
#include "ECSTestFailurePoints.h"

namespace cgems::ecs::entity {
    struct EntityID;
}

namespace cgems::ecs::world {
    using WorldID = std::uint64_t;

    class CGemsECSWorldsFactory;

    //struct EntityIDHash {
    //    std::size_t operator()(const entity::EntityID& id) const noexcept {
    //        std::size_t seed = std::hash<entity::EntityIndex>{}(id._index);
    //        seed ^= std::hash<std::uint32_t>{}(id._generation) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    //        seed ^= std::hash<std::size_t>{}(id._worldId) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    //        return seed;
    //    }
    //};

    class CGemsECSWorld {
    public:
        ~CGemsECSWorld() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsECSWorld);

        [[nodiscard]] WorldID worldID() const noexcept {
            return this->_worldID;
        }

        template<registry::ECSComponent>
        registry::ComponentTypeID registerComponent();

        [[nodiscard]] entity::EntityID createEntity();

        bool destroyEntity(const entity::EntityID& entityID);

        [[nodiscard]] bool hasEntity(const entity::EntityID& entityID) const noexcept;

        template<registry::ECSComponent Component>
        Component& addComponent(const entity::EntityID& entityID);

        template<registry::ECSComponent Component>
        bool removeComponent(const entity::EntityID& entityID);

        template<registry::ECSComponent Component>
        [[nodiscard]] Component* getComponent(const entity::EntityID& entityID);

        template<registry::ECSComponent Component>
        [[nodiscard]] const Component* getComponent(const entity::EntityID& entityID) const;

        template<typename... Filters>
        [[nodiscard]] query::CGemsECSQuery<Filters...>& query();

        template<registry::ECSComponent... Components>
        requires registry::ECSUniqueObjects<Components...>::value
        [[nodiscard]] archetype::ArchetypeSignature getArchetypeSignatureBasedOn(archetype::ArchetypeSignature signature = {});

        template<registry::ECSComponent... Components>
        requires registry::ECSUniqueObjects<Components...>::value
        [[nodiscard]] archetype::ArchetypeSignature getNewArchetypeSignatureWithoutComponents(archetype::ArchetypeSignature signature);

        buffer::CGemsECSCommandBuffer createCommandBuffer() {
            return buffer::CGemsECSCommandBuffer {*this};
        }

        void serialize(registry::BinaryWriter& writer) const;
        void deserialize(registry::BinaryReader& reader);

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

    private :
#ifdef CGEMS_BUILD_TESTS
        friend class ECSWorldExceptionTests;
#endif
        friend class CGemsECSWorldsFactory;

        explicit CGemsECSWorld(const WorldID worldID)
            : _worldID(worldID) {}

        struct EntityLocation {
            archetype::CGemsArchetype* _archetype;
            archetype::ArchetypeEntityIndex _archetypeEntityIndex;
        };

        void checkStructuralOperation() const {
            if (this->_blockOperation) {
                throw exc::CGemsException("Tried to execute world operations in forEach! Use command buffer instead!");
            }
        }

        archetype::ArchetypeEntityIndex migrateEntity(archetype::CGemsArchetype& source, archetype::CGemsArchetype& destination, archetype::ArchetypeEntityIndex sourceIndex);

        WorldID _worldID{};
        bool _blockOperation {false};
        registry::CGemsComponentsRegistry _componentsRegistry {};
        entity::CGemsEntityManager _entityManager {};
        archetype::CGemsArchetypesManager _archetypesManager {_componentsRegistry};
        query::CGemsECSQueryManager _queryManager {_archetypesManager, _componentsRegistry};
        std::unordered_map<entity::EntityIndex, EntityLocation> _entityLocations;
    };

    class CGemsECSWorldsFactory {
    public:
        [[nodiscard]] static std::unique_ptr<CGemsECSWorld> createWorld();

    private:
        inline static std::mutex _mutex{};
        inline static WorldID _nextWorldID{};
    };
}

#include "ECSWorld.tpp"