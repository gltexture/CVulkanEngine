//
// Created by gltex on 19.12.2026.
//

#include <algorithm>
#include <array>
#include <memory>
#include <ranges>
#include <vector>

#include <random>
#include <gtest/gtest.h>

#include "CommonCore/ECS/ECSworld.h"

using namespace cgems::ecs;

namespace {
    namespace {
        struct Position {
            float x{};
            float y{};
            bool operator==(const Position&) const = default;
        };
    }

    namespace {
        struct Velocity {
            float x{};
            float y{};
            bool operator==(const Velocity&) const = default;
        };
    }
}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<Position> {
        static constexpr ComponentGUID ID = 1001;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<Velocity> {
        static constexpr ComponentGUID ID = 1002;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };
}

namespace cgems::ecs::world {

    class ECSWorldExceptionTests : public testing::Test {
    protected:
        std::unique_ptr<CGemsECSWorld> world =
            CGemsECSWorldsFactory::createWorld();

        void setFailurePoint(const ECSAutoTestFailurePoint point) {
            world->_failurePoint = point;
        }

        [[nodiscard]] std::size_t entityLocationCount() const {
            return world->_entityLocations.size();
        }

        [[nodiscard]] std::size_t entityRecordCount() const {
            return world->_entityManager._entities.size();
        }

        [[nodiscard]] std::size_t freeIndexCount() const {
            return world->_entityManager._freeIndices.size();
        }

        [[nodiscard]] std::size_t activeEntityCount() const {
            return static_cast<std::size_t>(
                std::ranges::count_if(world->_entityManager._entities,
                    [](const auto& record) {
                        return record._active;
                    }
                )
            );
        }

        [[nodiscard]] std::size_t archetypeCount() const {
            return world->_archetypesManager._archetypes.size();
        }

        [[nodiscard]] std::size_t archetypeEntityCount() const {
            std::size_t count = 0;
            for (const auto& archetype : world->_archetypesManager._archetypes | std::views::values) {
                count += archetype->getEntityCount();
            }
            return count;
        }

        [[nodiscard]] std::size_t nonEmptyArchetypeCount() const {
            std::size_t count = 0;
            for (const auto& archetype : world->_archetypesManager._archetypes | std::views::values) {
                if (!archetype->isEmpty()) {
                    ++count;
                }
            }
            return count;
        }

        void expectArchetypesAreEmpty() const {
            EXPECT_EQ(archetypeEntityCount(), 0);
            EXPECT_EQ(nonEmptyArchetypeCount(), 0);
        }

        void expectEntityManagerIsEmpty() const {
            EXPECT_EQ(activeEntityCount(), 0);
        }

        void expectArchetypesAreConsistent() const {
            for (const auto& archetype : world->_archetypesManager._archetypes | std::views::values) {
                ASSERT_NE(archetype, nullptr);
                EXPECT_EQ(
                    archetype->_entities.size(),
                    archetype->getEntityCount()
                );
                EXPECT_EQ(
                    archetype->isEmpty(),
                    archetype->_entities.empty()
                );
                for (const auto entityIndex : archetype->_entities) {
                    EXPECT_LT(entityIndex, world->_entityManager._entities.size());
                    if (entityIndex < world->_entityManager._entities.size()) {
                        EXPECT_TRUE(
                            world->_entityManager._entities[entityIndex]._active
                        );
                    }
                }
            }
        }

        void expectEveryActiveEntityBelongsToArchetype() const {
            const auto& entities = world->_entityManager._entities;
            for (std::size_t index = 0; index < entities.size(); ++index) {
                if (!entities[index]._active) {
                    continue;
                }
                std::size_t occurrences = 0;
                for (const auto& archetype : world->_archetypesManager._archetypes | std::views::values) {
                    occurrences += static_cast<std::size_t>(
                        std::ranges::count(archetype->_entities, index)
                    );
                }
                EXPECT_EQ(occurrences, 1) << "Active entity " << index << " must belong to exactly one archetype";
            }
        }

        void expectEntityManagerIsConsistent() const {
            const auto& entities = world->_entityManager._entities;
            const auto& freeIndices = world->_entityManager._freeIndices;
            std::vector<bool> visited(entities.size(), false);
            for (const auto index : freeIndices) {
                ASSERT_LT(index, entities.size()) << "Free index points outside entity storage";
                EXPECT_FALSE(entities[index]._active) << "Active entity index found in free list";
                EXPECT_FALSE(visited[index]) << "Duplicate index found in free list";
                visited[index] = true;
            }
        }

        void expectWorldIsEmpty() const {
            EXPECT_EQ(entityLocationCount(), 0);
            expectEntityManagerIsEmpty();
            expectEntityManagerIsConsistent();
            expectArchetypesAreEmpty();
            expectArchetypesAreConsistent();
            expectEveryActiveEntityBelongsToArchetype();
        }

        [[nodiscard]] bool expectWorldIsUsable() {
            entity::EntityID entityID{};
            try {
                entityID = world->createEntity();
            } catch (const std::exception& exception) {
                ADD_FAILURE() << "createEntity() threw unexpectedly: " << exception.what();
                return false;
            }
            EXPECT_TRUE(world->hasEntity(entityID));
            if (!world->hasEntity(entityID)) {
                return false;
            }
            const bool destroyed = world->destroyEntity(entityID);
            EXPECT_TRUE(destroyed);
            EXPECT_FALSE(world->hasEntity(entityID));
            return destroyed;
        }

        void expectWorldIsConsistent() const {
            const auto activeCount = activeEntityCount();

            EXPECT_EQ(entityLocationCount(), activeCount);
            EXPECT_EQ(archetypeEntityCount(), activeCount);

            expectEntityManagerIsConsistent();
            expectArchetypesAreConsistent();
            expectEveryActiveEntityBelongsToArchetype();
        }
    };

    TEST_F(ECSWorldExceptionTests, DestroyInvalidEntityReturnsFalse) {
        constexpr entity::EntityID invalidEntity{};
        EXPECT_FALSE(world->destroyEntity(invalidEntity));
        expectWorldIsEmpty();
        expectWorldIsConsistent();
        EXPECT_TRUE(expectWorldIsUsable());
    }

    TEST_F(ECSWorldExceptionTests, DestroyEntityFromAnotherWorldReturnsFalse) {
        const auto otherWorld = CGemsECSWorldsFactory::createWorld();
        ASSERT_NE(otherWorld, nullptr);
        const auto entityID = otherWorld->createEntity();
        EXPECT_FALSE(world->destroyEntity(entityID));
        EXPECT_TRUE(otherWorld->hasEntity(entityID));
        expectWorldIsEmpty();
        expectWorldIsConsistent();
        EXPECT_TRUE(otherWorld->destroyEntity(entityID));
    }

    TEST_F(ECSWorldExceptionTests, InvalidDestroyDoesNotCorruptWorld) {
        const auto firstEntity = world->createEntity();
        const auto secondEntity = world->createEntity();
        constexpr entity::EntityID invalidEntity{};
        EXPECT_FALSE(world->destroyEntity(invalidEntity));
        EXPECT_TRUE(world->hasEntity(firstEntity));
        EXPECT_TRUE(world->hasEntity(secondEntity));
        EXPECT_EQ(entityLocationCount(), 2);
        EXPECT_EQ(activeEntityCount(), 2);
        const auto thirdEntity = world->createEntity();
        EXPECT_TRUE(world->hasEntity(thirdEntity));
        EXPECT_EQ(entityLocationCount(), 3);
        EXPECT_EQ(activeEntityCount(), 3);
        EXPECT_TRUE(world->destroyEntity(firstEntity));
        EXPECT_TRUE(world->destroyEntity(secondEntity));
        EXPECT_TRUE(world->destroyEntity(thirdEntity));
        expectWorldIsEmpty();
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, DestroyStaleEntityDoesNotAffectNewEntity) {
        const auto oldEntity = world->createEntity();
        ASSERT_TRUE(world->destroyEntity(oldEntity));
        const auto newEntity = world->createEntity();
        EXPECT_FALSE(world->destroyEntity(oldEntity));
        EXPECT_TRUE(world->hasEntity(newEntity));
        EXPECT_EQ(entityLocationCount(), 1);
        EXPECT_EQ(activeEntityCount(), 1);
        EXPECT_TRUE(world->destroyEntity(newEntity));
        expectWorldIsEmpty();
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, WorldRemainsUsableAfterInvalidOperations) {
        constexpr entity::EntityID invalidEntity{};
        for (std::size_t i = 0; i < 100; ++i) {
            EXPECT_FALSE(world->destroyEntity(invalidEntity));
        }
        expectWorldIsEmpty();
        ASSERT_TRUE(expectWorldIsUsable());
        expectWorldIsEmpty();
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, CreateEntityRollsBackAfterEntityManagerCreateFailure) {
        setFailurePoint(failure_point::AFTER_ENTITY_MANAGER_CREATE);
        EXPECT_THROW(world->createEntity(), std::runtime_error);
        expectWorldIsEmpty();
        ASSERT_TRUE(expectWorldIsUsable());
        expectWorldIsEmpty();
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, CreateEntityRollsBackAfterArchetypeAddFailure) {
        setFailurePoint(failure_point::AFTER_ARCHETYPE_ADD);
        EXPECT_THROW(world->createEntity(), std::runtime_error);
        expectWorldIsEmpty();
        ASSERT_TRUE(expectWorldIsUsable());
        expectWorldIsEmpty();
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, CreateEntityRollsBackAfterEntityLocationInsertFailure) {
        setFailurePoint(failure_point::AFTER_ENTITY_LOCATION_INSERT);
        EXPECT_THROW(world->createEntity(), std::runtime_error);
        expectWorldIsEmpty();
        ASSERT_TRUE(expectWorldIsUsable());
        expectWorldIsEmpty();
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, CreateEntityWorldRecoversAfterMultipleFailures) {
        const std::array failurePoints {
            failure_point::AFTER_ENTITY_MANAGER_CREATE,
            failure_point::AFTER_ARCHETYPE_ADD,
            failure_point::AFTER_ENTITY_LOCATION_INSERT
        };
        for (const auto point : failurePoints) {
            setFailurePoint(point);
            EXPECT_THROW(world->createEntity(), std::runtime_error);
            expectWorldIsEmpty();
            ASSERT_TRUE(expectWorldIsUsable());
            expectWorldIsEmpty();
            expectWorldIsConsistent();
        }
    }

    TEST_F(ECSWorldExceptionTests, CreateEntityWorksAfterRollbackStressTest) {
        setFailurePoint(failure_point::AFTER_ENTITY_LOCATION_INSERT);
        EXPECT_THROW(world->createEntity(), std::runtime_error);
        expectWorldIsEmpty();
        constexpr std::size_t ENTITY_COUNT = 100;
        std::vector<entity::EntityID> entities;
        entities.reserve(ENTITY_COUNT);
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            ASSERT_NO_THROW({entities.emplace_back(world->createEntity());});
        }
        EXPECT_EQ(entityLocationCount(), ENTITY_COUNT);
        EXPECT_EQ(activeEntityCount(), ENTITY_COUNT);
        EXPECT_EQ(archetypeEntityCount(), ENTITY_COUNT);
        expectWorldIsConsistent();
        for (const auto& entityID : entities) {
            EXPECT_TRUE(world->hasEntity(entityID));
        }
        for (const auto& entityID : entities) {
            EXPECT_TRUE(world->destroyEntity(entityID));
        }
        expectWorldIsEmpty();
    }

    TEST_F(ECSWorldExceptionTests, AddComponentRollsBackAfterDestinationValidationFailure) {
        world->registerComponent<Position>();
        world->registerComponent<Velocity>();
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->_failurePoint = failure_point::AFTER_DESTINATION_VALIDATION;
        EXPECT_THROW(world->addComponent<Velocity>(entityID), std::exception);
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entityID), (Position{10.0f, 20.0f}));
        EXPECT_EQ(world->getComponent<Velocity>(entityID), nullptr);
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, RemoveComponentRollsBackAfterDestinationValidationFailure) {
        world->registerComponent<Position>();
        world->registerComponent<Velocity>();
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {3.0f, 4.0f};
        world->_failurePoint = failure_point::AFTER_DESTINATION_VALIDATION;
        EXPECT_THROW(world->removeComponent<Velocity>(entityID), std::exception);
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        ASSERT_NE(world->getComponent<Velocity>(entityID), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entityID), (Position{10.0f, 20.0f}));
        EXPECT_EQ(*world->getComponent<Velocity>(entityID), (Velocity{3.0f, 4.0f}));
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, AddComponentRollsBackAfterComponentMigrationFailure) {
        world->registerComponent<Position>();
        world->registerComponent<Velocity>();
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->_failurePoint = failure_point::AFTER_COMPONENT_MIGRATION;
        EXPECT_THROW(world->addComponent<Velocity>(entityID), std::exception);
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entityID), (Position{10.0f, 20.0f}));
        EXPECT_EQ(world->getComponent<Velocity>(entityID), nullptr);
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, RemoveComponentRollsBackAfterComponentMigrationFailure) {
        world->registerComponent<Position>();
        world->registerComponent<Velocity>();
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {3.0f, 4.0f};
        world->_failurePoint = failure_point::AFTER_COMPONENT_MIGRATION;
        EXPECT_THROW(world->removeComponent<Velocity>(entityID), std::exception);
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        ASSERT_NE(world->getComponent<Velocity>(entityID), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entityID), (Position{10.0f, 20.0f}));
        EXPECT_EQ(*world->getComponent<Velocity>(entityID), (Velocity{3.0f, 4.0f}));
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, AddComponentRollsBackAfterDestinationAddFailure) {
        world->registerComponent<Position>();
        world->registerComponent<Velocity>();
        const auto entityID = world->createEntity();
        auto& position = world->addComponent<Position>(entityID);
        position = {.x = 10.0f, .y = 20.0f};
        world->_failurePoint = failure_point::AFTER_DESTINATION_ADD;
        EXPECT_THROW(world->addComponent<Velocity>(entityID), std::exception);
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entityID), (Position{10.0f, 20.0f}));
        EXPECT_EQ(world->getComponent<Velocity>(entityID), nullptr);
        expectWorldIsConsistent();
    }

    TEST_F(ECSWorldExceptionTests, RemoveComponentRollsBackAfterDestinationAddFailure) {
        world->registerComponent<Position>();
        world->registerComponent<Velocity>();
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {3.0f, 4.0f};
        world->_failurePoint = failure_point::AFTER_DESTINATION_ADD;
        EXPECT_THROW(world->removeComponent<Velocity>(entityID), std::exception);
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        ASSERT_NE(world->getComponent<Velocity>(entityID), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entityID), (Position{10.0f, 20.0f}));
        EXPECT_EQ(*world->getComponent<Velocity>(entityID), (Velocity{3.0f, 4.0f}));
        expectWorldIsConsistent();
    }
}