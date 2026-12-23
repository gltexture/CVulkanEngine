
//
// Created by gltex on 21.12.2026.
//

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <variant>

#include "CommonCore/ECS/ECSBuffer.h"
#include "CommonCore/ECS/ECSWorld.h"

namespace cgems::ecs::world::command_buffer_tests {
    struct Position {
        int x{};
        int y{};

        bool operator==(const Position&) const = default;
    };

    struct Velocity {
        int x{};
        int y{};

        bool operator==(const Velocity&) const = default;
    };

    struct Health {
        int value{};

        bool operator==(const Health&) const = default;
    };

    struct UnregisteredComponent {
        int value{};
    };

}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<world::command_buffer_tests::Position> {
        static constexpr ComponentGUID ID = 9501;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::command_buffer_tests::Velocity> {
        static constexpr ComponentGUID ID = 9502;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::command_buffer_tests::Health> {
        static constexpr ComponentGUID ID = 9503;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::command_buffer_tests::UnregisteredComponent> {
        static constexpr ComponentGUID ID = 9504;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

}

namespace cgems::ecs::world::command_buffer_tests {
    using namespace cgems::ecs;

    class ECSCommandBufferTests : public ::testing::Test {
    protected:
        std::unique_ptr<CGemsECSWorld> world;
        std::unique_ptr<buffer::CGemsECSCommandBuffer> buffer;

        std::vector<std::optional<entity::EntityID>>& deferredEntities() {
            return buffer->_deferredEntities;
        }

        void SetUp() override {
            world = CGemsECSWorldsFactory::createWorld();
            world->registerComponent<Position>();
            world->registerComponent<Velocity>();
            world->registerComponent<Health>();
            buffer = std::make_unique<buffer::CGemsECSCommandBuffer>(*world);
        }

        entity::EntityID createPositionEntity(const int x = 0, const int y = 0) {
            const auto entity = world->createEntity();
            world->addComponent<Position>(entity) = Position{x, y};
            return entity;
        }

        entity::EntityID createVelocityEntity(const int x = 0, const int y = 0) {
            const auto entity = world->createEntity();
            world->addComponent<Velocity>(entity) = Velocity{x, y};
            return entity;
        }

        template<typename... Filters>
        std::size_t countEntities() {
            std::size_t count{};
            world->template query<Filters...>().forEach(
                [&](auto&) {
                    ++count;
                }
            );
            return count;
        }

        entity::EntityID resolve(const buffer::DeferredEntityID& id) {
            return buffer->resolveEntity(buffer::EntityReference{id});
        }
    };

    TEST_F(ECSCommandBufferTests, InitiallyEmpty) {
        EXPECT_TRUE(buffer->empty());
        EXPECT_EQ(buffer->size(), 0);
    }

    TEST_F(ECSCommandBufferTests, CreateEntityAddsOneCommand) {
        const auto deferred = buffer->createEntity();
        EXPECT_FALSE(buffer->empty());
        EXPECT_EQ(buffer->size(), 1);
        EXPECT_EQ(deferred._index, 0);
    }

    TEST_F(ECSCommandBufferTests, MultipleCommandsIncreaseSize) {
        const auto entity = buffer->createEntity();
        buffer->addComponent<Position>(entity, 10, 20);
        buffer->addComponent<Velocity>(entity, 1, 2);
        buffer->removeComponent<Position>(entity);
        EXPECT_EQ(buffer->size(), 4);
    }

    TEST_F(ECSCommandBufferTests, ClearRemovesAllCommandsAndDeferredEntities) {
        const auto first = buffer->createEntity();
        const auto second = buffer->createEntity();
        buffer->addComponent<Position>(first, 10, 20);
        buffer->addComponent<Velocity>(second, 1, 2);
        ASSERT_EQ(buffer->size(), 4);
        ASSERT_EQ(deferredEntities().size(), 2);
        buffer->clear();
        EXPECT_TRUE(buffer->empty());
        EXPECT_EQ(buffer->size(), 0);
        EXPECT_TRUE(deferredEntities().empty());
    }

    TEST_F(ECSCommandBufferTests, ClearDoesNotModifyWorld) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->clear();
        EXPECT_EQ(countEntities<>(), 0);
        EXPECT_TRUE(buffer->empty());
    }

    TEST_F(ECSCommandBufferTests, DeferredEntityIDsAreUnique) {
        const auto first = buffer->createEntity();
        const auto second = buffer->createEntity();
        const auto third = buffer->createEntity();
        EXPECT_EQ(first._index, 0);
        EXPECT_EQ(second._index, 1);
        EXPECT_EQ(third._index, 2);
        EXPECT_NE(first, second);
        EXPECT_NE(second, third);
        EXPECT_NE(first, third);
    }

    TEST_F(ECSCommandBufferTests, ResolveDeferredEntityBeforeExecuteThrows) {
        const auto deferred = buffer->createEntity();
        EXPECT_THROW(
            buffer->resolveEntity(buffer::EntityReference{deferred}),
            std::bad_optional_access
        );
    }

    TEST_F(ECSCommandBufferTests, ResolveDeferredEntityAfterExecute) {
        const auto deferred = buffer->createEntity();
        buffer->execute();
        const auto entity = resolve(deferred);
        EXPECT_TRUE(world->hasEntity(entity));
    }

    TEST_F(ECSCommandBufferTests, ResolveOutOfRangeDeferredEntityThrows) {
        const buffer::DeferredEntityID invalid{999};
        EXPECT_THROW(buffer->resolveEntity(buffer::EntityReference{invalid}), exc::CGemsException);
    }

    TEST_F(ECSCommandBufferTests, ResolveRegularEntityReturnsSameID) {
        const auto entity = world->createEntity();
        const auto resolved = buffer->resolveEntity(buffer::EntityReference{entity});
        EXPECT_EQ(resolved, entity);
    }

    TEST_F(ECSCommandBufferTests, ExecuteCreatesEntity) {
        const auto deferred = buffer->createEntity();
        EXPECT_EQ(countEntities<>(), 0);
        buffer->execute();
        EXPECT_EQ(countEntities<>(), 1);
        EXPECT_TRUE(world->hasEntity(resolve(deferred)));
    }

    TEST_F(ECSCommandBufferTests, ExecuteCreatesMultipleEntities) {
        const auto first = buffer->createEntity();
        const auto second = buffer->createEntity();
        const auto third = buffer->createEntity();
        buffer->execute();
        EXPECT_TRUE(world->hasEntity(resolve(first)));
        EXPECT_TRUE(world->hasEntity(resolve(second)));
        EXPECT_TRUE(world->hasEntity(resolve(third)));
        EXPECT_EQ(countEntities<>(), 3);
    }

    TEST_F(ECSCommandBufferTests, ExecuteClearsBuffer) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->execute();
        EXPECT_TRUE(buffer->empty());
        EXPECT_EQ(buffer->size(), 0);
        EXPECT_FALSE(deferredEntities().empty());
    }

    TEST_F(ECSCommandBufferTests, ExecuteEmptyBufferDoesNothing) {
        EXPECT_NO_THROW(buffer->execute());
        EXPECT_TRUE(buffer->empty());
        EXPECT_EQ(countEntities<>(), 0);
    }

    TEST_F(ECSCommandBufferTests, ExecuteCanBeCalledMultipleTimes) {
        const auto first = buffer->createEntity();
        buffer->execute();
        const auto firstID = resolve(first);
        EXPECT_TRUE(world->hasEntity(firstID));
        const auto second = buffer->createEntity();
        buffer->execute();
        const auto secondID = resolve(second);
        EXPECT_TRUE(world->hasEntity(firstID));
        EXPECT_TRUE(world->hasEntity(secondID));
        EXPECT_NE(firstID, secondID);
    }

    TEST_F(ECSCommandBufferTests, AddComponentToDeferredEntity) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->execute();
        const auto entity = resolve(deferred);
        const auto* position = world->getComponent<Position>(entity);
        ASSERT_NE(position, nullptr);
        EXPECT_EQ(*position, (Position{10, 20}));
    }

    TEST_F(ECSCommandBufferTests, AddMultipleComponentsToDeferredEntity) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->addComponent<Velocity>(deferred, 3, 4);
        buffer->addComponent<Health>(deferred, 100);
        buffer->execute();
        const auto entity = resolve(deferred);
        ASSERT_NE(world->getComponent<Position>(entity), nullptr);
        ASSERT_NE(world->getComponent<Velocity>(entity), nullptr);
        ASSERT_NE(world->getComponent<Health>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entity), (Position{10, 20}));
        EXPECT_EQ(*world->getComponent<Velocity>(entity), (Velocity{3, 4}));
        EXPECT_EQ(world->getComponent<Health>(entity)->value, 100);
    }

    TEST_F(ECSCommandBufferTests, AddComponentToExistingEntity) {
        const auto entity = world->createEntity();
        buffer->addComponent<Position>(entity, 10, 20);
        buffer->execute();
        const auto* position = world->getComponent<Position>(entity);
        ASSERT_NE(position, nullptr);
        EXPECT_EQ(*position, (Position{10, 20}));
    }

    TEST_F(ECSCommandBufferTests, AddComponentPreservesExistingComponents) {
        const auto entity = createPositionEntity(10, 20);
        buffer->addComponent<Velocity>(entity, 3, 4);
        buffer->execute();
        ASSERT_NE(world->getComponent<Position>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entity), (Position{10, 20}));
        ASSERT_NE(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Velocity>(entity), (Velocity{3, 4}));
    }

    TEST_F(ECSCommandBufferTests, AddSameComponentTwice) {
        const auto entity = world->createEntity();
        buffer->addComponent<Position>(entity, 10, 20);
        buffer->addComponent<Position>(entity, 30, 40);
        buffer->execute();
        const auto* position = world->getComponent<Position>(entity);
        ASSERT_NE(position, nullptr);
        EXPECT_EQ(*position, (Position{30, 40}));
    }

    TEST_F(ECSCommandBufferTests, RemoveComponentFromExistingEntity) {
        const auto entity = createPositionEntity(10, 20);
        buffer->removeComponent<Position>(entity);
        buffer->execute();
        EXPECT_EQ(world->getComponent<Position>(entity), nullptr);
        EXPECT_TRUE(world->hasEntity(entity));
    }

    TEST_F(ECSCommandBufferTests, RemoveComponentFromDeferredEntity) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->removeComponent<Position>(deferred);
        buffer->execute();
        const auto entity = resolve(deferred);
        EXPECT_TRUE(world->hasEntity(entity));
        EXPECT_EQ(world->getComponent<Position>(entity), nullptr);
    }

    TEST_F(ECSCommandBufferTests, RemoveOneOfMultipleComponents) {
        const auto entity = world->createEntity();
        world->addComponent<Position>(entity) = Position{10, 20};
        world->addComponent<Velocity>(entity) = Velocity{3, 4};
        buffer->removeComponent<Position>(entity);
        buffer->execute();
        EXPECT_EQ(world->getComponent<Position>(entity), nullptr);
        ASSERT_NE(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Velocity>(entity), (Velocity{3, 4}));
    }

    TEST_F(ECSCommandBufferTests, DestroyExistingEntity) {
        const auto entity = createPositionEntity(10, 20);
        buffer->destroyEntity(entity);
        buffer->execute();
        EXPECT_FALSE(world->hasEntity(entity));
    }

    TEST_F(ECSCommandBufferTests, DestroyDeferredEntity) {
        const auto deferred = buffer->createEntity();
        buffer->destroyEntity(deferred);
        buffer->execute();
        EXPECT_FALSE(world->hasEntity(resolve(deferred)));
    }

    TEST_F(ECSCommandBufferTests, DestroyEntityAfterAddingComponents) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->addComponent<Velocity>(deferred, 1, 2);
        buffer->destroyEntity(deferred);
        buffer->execute();
        EXPECT_FALSE(world->hasEntity(resolve(deferred)));
    }

    TEST_F(ECSCommandBufferTests, CommandsAreExecutedInInsertionOrder) {
        const auto deferred = buffer->createEntity();
        buffer->addComponent<Position>(deferred, 10, 20);
        buffer->removeComponent<Position>(deferred);
        buffer->addComponent<Velocity>(deferred, 3, 4);
        buffer->execute();
        const auto entity = resolve(deferred);
        EXPECT_EQ(world->getComponent<Position>(entity), nullptr);
        ASSERT_NE(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Velocity>(entity), (Velocity{3, 4}));
    }

    TEST_F(ECSCommandBufferTests, DestroyThenAddComponentThrows) {
        const auto entity = createPositionEntity();
        buffer->destroyEntity(entity);
        buffer->addComponent<Velocity>(entity, 1, 2);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
        EXPECT_FALSE(world->hasEntity(entity));
    }

    TEST_F(ECSCommandBufferTests, AddThenDestroyThenAddComponentThrows) {
        const auto entity = world->createEntity();
        buffer->addComponent<Position>(entity, 10, 20);
        buffer->destroyEntity(entity);
        buffer->addComponent<Velocity>(entity, 1, 2);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
        EXPECT_FALSE(world->hasEntity(entity));
    }

    TEST_F(ECSCommandBufferTests, AddComponentToNonexistentEntityThrows) {
        const entity::EntityID invalidEntity{999999};
        buffer->addComponent<Position>(invalidEntity, 10, 20);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
    }

    TEST_F(ECSCommandBufferTests, RemoveComponentFromNonexistentEntityThrows) {
        const entity::EntityID invalidEntity{999999};
        buffer->removeComponent<Position>(invalidEntity);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
    }

    TEST_F(ECSCommandBufferTests, DestroyNonexistentEntityThrows) {
        const entity::EntityID invalidEntity{999999};
        buffer->destroyEntity(invalidEntity);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
    }

    TEST_F(ECSCommandBufferTests, AddUnregisteredComponentThrows) {
        const auto entity = world->createEntity();
        buffer->addComponent<UnregisteredComponent>(entity, 10);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
    }

    TEST_F(ECSCommandBufferTests, InvalidDeferredEntityReferenceThrows) {
        const buffer::DeferredEntityID invalid{999};
        buffer->addComponent<Position>(invalid, 10, 20);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
    }

    TEST_F(ECSCommandBufferTests, FailedCommandRemainsInBuffer) {
        const entity::EntityID invalidEntity{999999};
        buffer->addComponent<Position>(invalidEntity, 10, 20);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
        EXPECT_FALSE(buffer->empty());
        EXPECT_EQ(buffer->size(), 1);
    }

    TEST_F(ECSCommandBufferTests, SuccessfullyExecutedCommandsAreRemovedAfterFailure) {
        const auto deferred = buffer->createEntity();
        const entity::EntityID invalidEntity{999999};
        buffer->addComponent<Position>(invalidEntity, 10, 20);
        ASSERT_EQ(buffer->size(), 2);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
        EXPECT_EQ(buffer->size(), 1);
        EXPECT_FALSE(buffer->empty());
        EXPECT_TRUE(deferredEntities().size() == 1);
        EXPECT_TRUE(deferredEntities()[deferred._index].has_value());
        EXPECT_TRUE(world->hasEntity(resolve(deferred)));
    }

    TEST_F(ECSCommandBufferTests, ClearAfterFailurePreservesCommittedCommands) {
        const auto entity = world->createEntity();
        buffer->addComponent<Position>(entity, 10, 20);
        const entity::EntityID invalidEntity{999999};
        buffer->addComponent<Velocity>(invalidEntity, 1, 2);
        EXPECT_THROW(buffer->execute(), exc::CGemsException);
        EXPECT_EQ(buffer->size(), 1);
        buffer->clear();
        EXPECT_NO_THROW(buffer->execute());
        EXPECT_EQ(buffer->size(), 0);
        EXPECT_TRUE(world->hasEntity(entity));
        ASSERT_NE(world->getComponent<Position>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Position>(entity), (Position{10, 20}));
    }

    TEST_F(ECSCommandBufferTests, ExecuteDuringForEachThrows) {
        int visits = 0;
        const auto entity = createPositionEntity(10, 20);
        buffer->addComponent<Velocity>(entity, 1, 2);
        world->query<query::With<Position>>().forEach(
            [&](auto&) {
                ++visits;
                EXPECT_THROW(buffer->execute(), exc::CGemsException);
            }
        );
        EXPECT_EQ(buffer->size(), 1);
        EXPECT_EQ(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_NO_THROW(buffer->execute());
        EXPECT_EQ(buffer->size(), 0);
        ASSERT_NE(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_EQ(*world->getComponent<Velocity>(entity), (Velocity{1, 2}));
        EXPECT_EQ(visits, 1);
    }

    TEST_F(ECSCommandBufferTests, CreateEntityDuringForEachThrows) {
        int visits = 0;
        world->createEntity();
        world->query<>().forEach(
            [&](auto&) {
                ++visits;
                EXPECT_THROW(world->createEntity(), exc::CGemsException);
            }
        );
        EXPECT_EQ(visits, 1);
    }

    TEST_F(ECSCommandBufferTests, AddComponentDuringForEachThrows) {
        int visits = 0;
        const auto entity = createPositionEntity();
        world->query<query::With<Position>>().forEach(
            [&](auto&) {
                ++visits;
                EXPECT_THROW(
                    world->addComponent<Velocity>(entity),
                    exc::CGemsException
                );
            }
        );
        EXPECT_EQ(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_EQ(visits, 1);
    }

    TEST_F(ECSCommandBufferTests, RemoveComponentDuringForEachThrows) {
        int visits = 0;
        const auto entity = createPositionEntity();
        world->query<query::With<Position>>().forEach(
            [&](auto&) {
                ++visits;
                EXPECT_THROW(
                    world->removeComponent<Position>(entity),
                    exc::CGemsException
                );
            }
        );
        EXPECT_NE(world->getComponent<Position>(entity), nullptr);
        EXPECT_EQ(visits, 1);
    }

    TEST_F(ECSCommandBufferTests, DestroyEntityDuringForEachThrows) {
        int visits = 0;
        const auto entity = createPositionEntity();
        world->query<query::With<Position>>().forEach(
            [&](auto&) {
                ++visits;
                EXPECT_THROW(
                    world->destroyEntity(entity),
                    exc::CGemsException
                );
            }
        );
        EXPECT_TRUE(world->hasEntity(entity));
        EXPECT_EQ(visits, 1);
    }

    TEST_F(ECSCommandBufferTests, ClearDuringForEachDoesNotModifyWorld) {
        int visits = 0;
        const auto entity = createPositionEntity();
        buffer->addComponent<Velocity>(entity, 1, 2);
        world->query<query::With<Position>>().forEach(
            [&](auto&) {
                ++visits;
                buffer->clear();
            }
        );
        EXPECT_TRUE(buffer->empty());
        EXPECT_EQ(world->getComponent<Velocity>(entity), nullptr);
        EXPECT_EQ(visits, 1);
    }

    TEST_F(ECSCommandBufferTests, RetryAfterRegistrationKeepsPayloadAndExecutesTailOnce) {
        const auto first = buffer->createEntity();
        buffer->addComponent<UnregisteredComponent>(first, 74);
        const auto last = buffer->createEntity();
        buffer->addComponent<Health>(last, 35);
        ASSERT_THROW(buffer->execute(), exc::CGemsException);
        ASSERT_EQ(countEntities<>(), 1);
        ASSERT_EQ(buffer->size(), 3);
        const auto original = resolve(first);
        EXPECT_THROW(resolve(last), std::bad_optional_access);
        world->registerComponent<UnregisteredComponent>();
        ASSERT_NO_THROW(buffer->execute());
        EXPECT_EQ(resolve(first), original);
        ASSERT_NE(world->getComponent<UnregisteredComponent>(original), nullptr);
        EXPECT_EQ(world->getComponent<UnregisteredComponent>(original)->value, 74);
        ASSERT_NE(world->getComponent<Health>(resolve(last)), nullptr);
        EXPECT_EQ(world->getComponent<Health>(resolve(last))->value, 35);
        EXPECT_TRUE(buffer->empty());
        buffer->execute();
        EXPECT_EQ(countEntities<>(), 2);
    }
}
