
//
// Created by ded on 21.12.2026.
//

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>

#include "CommonCore/ECS/ECSWorld.h"

namespace cgems::ecs::world::nested_tests {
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
}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<world::nested_tests::Position> {
        static constexpr ComponentGUID ID = 9401;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::nested_tests::Velocity> {
        static constexpr ComponentGUID ID = 9402;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::nested_tests::Health> {
        static constexpr ComponentGUID ID = 9403;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

}

namespace cgems::ecs::world {
    class ECSQueryNestedTests : public testing::Test {
    protected:
        using Position = nested_tests::Position;
        using Velocity = nested_tests::Velocity;
        using Health = nested_tests::Health;

        std::unique_ptr<CGemsECSWorld> world;

        void SetUp() override {
            world = CGemsECSWorldsFactory::createWorld();
            world->registerComponent<Position>();
            world->registerComponent<Velocity>();
            world->registerComponent<Health>();
        }

        template<registry::CGemsECSComponent... Components>
        entity::EntityID createEntityWith() {
            const auto entityID = world->createEntity();
            (world->addComponent<Components>(entityID), ...);
            return entityID;
        }

        entity::EntityID createPositionEntity(int x = 0, int y = 0) {
            const auto entityID = createEntityWith<Position>();
            *world->getComponent<Position>(entityID) = {x, y};
            return entityID;
        }

        entity::EntityID createVelocityEntity(int x = 0, int y = 0) {
            const auto entityID = createEntityWith<Velocity>();
            *world->getComponent<Velocity>(entityID) = {x, y};
            return entityID;
        }

        entity::EntityID createHealthEntity(int value = 0) {
            const auto entityID = createEntityWith<Health>();
            world->getComponent<Health>(entityID)->value = value;
            return entityID;
        }

        entity::EntityID createPositionVelocityEntity(int positionX = 0, int velocityX = 0) {
            const auto entityID = createEntityWith<Position, Velocity>();
            world->getComponent<Position>(entityID)->x = positionX;
            world->getComponent<Velocity>(entityID)->x = velocityX;
            return entityID;
        }

        entity::EntityID createPositionHealthEntity(int positionX = 0, int health = 0) {
            const auto entityID = createEntityWith<Position, Health>();
            world->getComponent<Position>(entityID)->x = positionX;
            world->getComponent<Health>(entityID)->value = health;
            return entityID;
        }

        entity::EntityID createVelocityHealthEntity(int velocityX = 0, int health = 0) {
            const auto entityID = createEntityWith<Velocity, Health>();
            world->getComponent<Velocity>(entityID)->x = velocityX;
            world->getComponent<Health>(entityID)->value = health;
            return entityID;
        }

        template<typename... Filters>
        std::size_t countEntities() {
            std::size_t count = 0;
            world->query<Filters...>().forEach(
                [&count](auto&) {
                    ++count;
                }
            );
            return count;
        }
    };

    TEST_F(ECSQueryNestedTests, NestedQueryDoesNotThrow) {
        createPositionEntity(10);
        createPositionEntity(20);
        createVelocityEntity(1);
        createVelocityEntity(2);
        EXPECT_NO_THROW({
            world->query<query::Read<Position>>().forEach(
                [&](auto&) {
                    world->query<query::Read<Velocity>>().forEach(
                        [&](auto&) {
                        }
                    );
                }
            );
        });
    }

    TEST_F(ECSQueryNestedTests, NestedQueryReturnsCorrectEntities) {
        createPositionEntity(10);
        createPositionEntity(20);
        createHealthEntity(100);
        createHealthEntity(200);
        createVelocityEntity(1);
        std::size_t outerCount = 0;
        std::size_t innerCount = 0;
        world->query<query::Read<Position>>().forEach(
            [&](auto&) {
                ++outerCount;
                std::size_t currentInnerCount = 0;
                world->query<query::Read<Health>>().forEach(
                    [&](auto& context) {
                        ++currentInnerCount;
                        const auto value = context.template read<Health>().value;
                        EXPECT_TRUE(value == 100 || value == 200);
                    }
                );
                EXPECT_EQ(currentInnerCount, 2);
                innerCount += currentInnerCount;
            }
        );
        EXPECT_EQ(outerCount, 2);
        EXPECT_EQ(innerCount, 4);
    }

    TEST_F(ECSQueryNestedTests, NestedQueryDoesNotBreakOuterIteration) {
        createPositionEntity(10);
        createPositionEntity(20);
        createPositionEntity(30);
        createVelocityEntity(1);
        createVelocityEntity(2);
        std::size_t outerCount = 0;
        std::size_t totalInnerCount = 0;
        world->query<query::Read<Position>>().forEach(
            [&](auto&) {
                ++outerCount;
                world->query<query::Read<Velocity>>().forEach(
                    [&](auto&) {
                        ++totalInnerCount;
                    }
                );
                EXPECT_EQ(outerCount, totalInnerCount / 2);
            }
        );
        EXPECT_EQ(outerCount, 3);
        EXPECT_EQ(totalInnerCount, 6);
    }

    TEST_F(ECSQueryNestedTests, MultipleNestedQueries) {
        createPositionEntity(10);
        createPositionEntity(20);
        createVelocityEntity(1);
        createVelocityEntity(2);
        createVelocityEntity(3);
        createHealthEntity(100);
        createHealthEntity(200);
        std::size_t outerCount = 0;
        std::size_t velocityCount = 0;
        std::size_t healthCount = 0;
        world->query<query::Read<Position>>().forEach(
            [&](auto&) {
                ++outerCount;
                world->query<query::Read<Velocity>>().forEach(
                    [&](auto&) {
                        ++velocityCount;
                    }
                );
                world->query<query::Read<Health>>().forEach(
                    [&](auto&) {
                        ++healthCount;
                    }
                );
            }
        );
        EXPECT_EQ(outerCount, 2);
        EXPECT_EQ(velocityCount, 6);
        EXPECT_EQ(healthCount, 4);
    }

    TEST_F(ECSQueryNestedTests, NestedQueryWithDifferentFilters) {
        createPositionVelocityEntity(10, 1);
        createPositionVelocityEntity(20, 2);
        createPositionHealthEntity(30, 100);
        createVelocityEntity(3);
        createHealthEntity(200);
        std::size_t outerCount = 0;
        std::size_t innerCount = 0;
        world->query<query::With<Position>>().forEach(
            [&](auto&) {
                ++outerCount;
                world->query<query::With<Velocity>, query::Without<Health>>().forEach(
                    [&](auto&) {
                        ++innerCount;
                    }
                );
            }
        );
        EXPECT_EQ(outerCount, 3);
        EXPECT_EQ(innerCount, 9);
    }

    TEST_F(ECSQueryNestedTests, NestedQueryCanReadComponents) {
        createPositionEntity(10);
        createPositionEntity(20);
        createHealthEntity(100);
        createHealthEntity(200);
        std::size_t readCount = 0;
        world->query<query::Read<Position>>().forEach(
            [&](auto& outerContext) {
                const auto& position = outerContext.template read<Position>();
                EXPECT_TRUE(position.x == 10 || position.x == 20);
                world->query<query::Read<Health>>().forEach(
                    [&](auto& innerContext) {
                        const auto& health = innerContext.template read<Health>();
                        EXPECT_TRUE(health.value == 100 || health.value == 200);
                        ++readCount;
                    }
                );
            }
        );
        EXPECT_EQ(readCount, 4);
    }

    TEST_F(ECSQueryNestedTests, NestedQueryCanWriteComponents) {
        createHealthEntity(100);
        const auto firstVelocity = createVelocityEntity(10);
        const auto secondVelocity = createVelocityEntity(20);
        world->query<query::Read<Health>>().forEach(
            [&](auto&) {
                world->query<query::Write<Velocity>>().forEach(
                    [&](auto& context) {
                        context.template write<Velocity>().x += 5;
                    }
                );
            }
        );
        EXPECT_EQ(world->getComponent<Velocity>(firstVelocity)->x, 15);
        EXPECT_EQ(world->getComponent<Velocity>(secondVelocity)->x, 25);
    }

    TEST_F(ECSQueryNestedTests, ThreeLevelsOfNestedQueries) {
        createPositionEntity(10);
        createPositionEntity(20);
        createVelocityEntity(1);
        createVelocityEntity(2);
        createVelocityEntity(3);
        createHealthEntity(100);
        createHealthEntity(200);
        std::size_t firstLevelCount = 0;
        std::size_t secondLevelCount = 0;
        std::size_t thirdLevelCount = 0;
        world->query<query::Read<Position>>().forEach(
            [&](auto&) {
                ++firstLevelCount;
                world->query<query::Read<Velocity>>().forEach(
                    [&](auto&) {
                        ++secondLevelCount;
                        world->query<query::Read<Health>>().forEach(
                            [&](auto&) {
                                ++thirdLevelCount;
                            }
                        );
                    }
                );
            }
        );
        EXPECT_EQ(firstLevelCount, 2);
        EXPECT_EQ(secondLevelCount, 6);
        EXPECT_EQ(thirdLevelCount, 12);
    }

    TEST_F(ECSQueryNestedTests, InnerExceptionReleasesOnlyTheInnerIteration) {
        const auto id = createPositionEntity(18);
        createHealthEntity(21);
        struct StopIteration {};
        int visits = 0;
        world->query<query::Read<Position>>().forEach([&](auto&) {
            ++visits;
            EXPECT_THROW(world->query<query::Read<Health>>().forEach([](auto&) { throw StopIteration{}; }), StopIteration);
            EXPECT_THROW(world->addComponent<Velocity>(id), exc::CGemsException);
        });
        ASSERT_EQ(visits, 1);
        ASSERT_EQ(world->getComponent<Velocity>(id), nullptr);
        ASSERT_NO_THROW(world->addComponent<Velocity>(id));
        EXPECT_TRUE(world->destroyEntity(id));
    }

}