//
// Created by ded on 21.12.2026.
//

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>

#include "CommonCore/ECS/ECSWorld.h"

namespace cgems::ecs::world::cache_tests {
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
    struct ComponentTraits<world::cache_tests::Position> {
        static constexpr ComponentGUID ID = 9301;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::cache_tests::Velocity> {
        static constexpr ComponentGUID ID = 9302;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::cache_tests::Health> {
        static constexpr ComponentGUID ID = 9303;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

}

namespace cgems::ecs::world {
    class ECSQueryCacheTests : public testing::Test {
    protected:
        using Position = cache_tests::Position;
        using Velocity = cache_tests::Velocity;
        using Health = cache_tests::Health;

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

        entity::EntityID createPositionVelocityEntity() {
            return createEntityWith<Position, Velocity>();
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

        template<typename... Filters>
        std::uint64_t queryInstanceID() {
            return world->query<Filters...>().getInstanceID();
        }
    };

    TEST_F(ECSQueryCacheTests, SameQueryUsesCache) {
        createPositionEntity();
        auto& firstQuery = world->query<query::With<Position>>();
        auto& secondQuery = world->query<query::With<Position>>();
        auto& thirdQuery = world->query<query::With<Position>>();
        EXPECT_EQ(&firstQuery, &secondQuery);
        EXPECT_EQ(&secondQuery, &thirdQuery);
    }

    TEST_F(ECSQueryCacheTests, DifferentFiltersUseDifferentCacheEntries) {
        createPositionEntity();
        createVelocityEntity();
        auto& positionQuery = world->query<query::With<Position>>();
        auto& velocityQuery = world->query<query::With<Velocity>>();
        EXPECT_NE(static_cast<const void*>(&positionQuery), static_cast<const void*>(&velocityQuery));
        EXPECT_EQ(countEntities<query::With<Position>>(), 1);
        EXPECT_EQ(countEntities<query::With<Velocity>>(), 1);
    }

    TEST_F(ECSQueryCacheTests, EquivalentFiltersUseSameDescriptor) {
        createPositionEntity();
        createVelocityEntity();
        auto& singleFilterQuery = world->query<query::With<Position>>();
        auto& duplicatedFilterQuery = world->query<query::With<Position>, query::With<Position>>();
        EXPECT_NE(static_cast<const void*>(&singleFilterQuery), static_cast<const void*>(&duplicatedFilterQuery));
        std::size_t singleCount = 0;
        std::size_t duplicatedCount = 0;
        singleFilterQuery.forEach([&](auto&) {
            ++singleCount;
        });
        duplicatedFilterQuery.forEach([&](auto&) {
            ++duplicatedCount;
        });
        EXPECT_EQ(singleCount, 1);
        EXPECT_EQ(duplicatedCount, 1);
        EXPECT_EQ(
            &singleFilterQuery,
            &world->query<query::With<Position>>()
        );
        auto* duplicatedCachedQuery =
            &world->query<
                query::With<Position>,
                query::With<Position>
            >();
        EXPECT_EQ(&duplicatedFilterQuery, duplicatedCachedQuery);
    }

    TEST_F(ECSQueryCacheTests, DifferentFilterOrderDoesNotCauseInvalidQueryCast) {
        const auto entityID = createPositionVelocityEntity();
        world->getComponent<Position>(entityID)->x = 10;
        world->getComponent<Velocity>(entityID)->x = 20;
        auto& firstQuery = world->query<
            query::With<Position>,
            query::Read<Velocity>
        >();
        auto& secondQuery = world->query<
            query::Read<Velocity>,
            query::With<Position>
        >();
        EXPECT_NE(static_cast<const void*>(&firstQuery), static_cast<const void*>(&secondQuery));
        auto* firstCachedQuery = &world->query<
            query::With<Position>,
            query::Read<Velocity>
        >();
        auto* secondCachedQuery = &world->query<
            query::Read<Velocity>,
            query::With<Position>
        >();
        EXPECT_EQ(&firstQuery, firstCachedQuery);
        EXPECT_EQ(&secondQuery, secondCachedQuery);
        std::size_t firstCount = 0;
        std::size_t secondCount = 0;
        firstQuery.forEach([&](auto& context) {
            ++firstCount;
            EXPECT_EQ(context.template read<Velocity>().x, 20);
        });
        secondQuery.forEach([&](auto& context) {
            ++secondCount;
            EXPECT_EQ(context.template read<Velocity>().x, 20);
        });
        EXPECT_EQ(firstCount, 1);
        EXPECT_EQ(secondCount, 1);
    }

    TEST_F(ECSQueryCacheTests, RequiredComponentInvalidatesQuery) {
        createPositionEntity();
        const auto oldQueryAddress = queryInstanceID<query::With<Position>>();
        EXPECT_EQ(countEntities<query::With<Position>>(), 1);
        createEntityWith<Position, Velocity>();
        auto& updatedQuery = world->query<query::With<Position>>();
        EXPECT_NE(
            oldQueryAddress,
            updatedQuery.getInstanceID()
        );
        EXPECT_EQ(countEntities<query::With<Position>>(), 2);
    }

    TEST_F(ECSQueryCacheTests, AnyOfComponentInvalidatesQuery) {
        createPositionEntity();
        const auto oldQueryAddress = queryInstanceID<query::AnyOf<Position, Velocity>>();
        EXPECT_EQ((countEntities<query::AnyOf<Position, Velocity>>()), 1);
        createEntityWith<Velocity, Health>();
        auto& updatedQuery = world->query<query::AnyOf<Position, Velocity>>();
        EXPECT_NE(oldQueryAddress, updatedQuery.getInstanceID());
        EXPECT_EQ((countEntities<query::AnyOf<Position, Velocity>>()), 2);
    }

    TEST_F(ECSQueryCacheTests, ExcludedOnlyQueryInvalidatesOnNewArchetype) {
        createVelocityEntity();
        const auto oldQueryAddress = queryInstanceID<query::Without<Position>>();
        EXPECT_EQ(countEntities<query::Without<Position>>(), 1);
        createHealthEntity();
        auto& updatedQuery = world->query<query::Without<Position>>();
        EXPECT_NE(oldQueryAddress, updatedQuery.getInstanceID());
        EXPECT_EQ(countEntities<query::Without<Position>>(), 2);
    }

    TEST_F(ECSQueryCacheTests, EmptyQueryInvalidatesOnNewArchetype) {
        createPositionEntity();
        const auto oldQueryAddress = queryInstanceID<>();
        EXPECT_EQ(countEntities<>(), 1);
        createVelocityEntity();
        auto& updatedQuery = world->query<>();
        EXPECT_NE(oldQueryAddress, updatedQuery.getInstanceID());
        EXPECT_EQ(countEntities<>(), 2);
    }

    TEST_F(ECSQueryCacheTests, QueryUpdatesAfterAddingComponent) {
        const auto firstEntity = createPositionEntity(10, 20);
        const auto oldQueryAddress = queryInstanceID<query::Read<Position>>();
        std::size_t oldCount = 0;
        world->query<query::Read<Position>>().forEach(
            [&](auto& context) {
                ++oldCount;
                EXPECT_EQ(
                    context.template read<Position>(),
                    (Position{10, 20})
                );
            }
        );
        ASSERT_EQ(oldCount, 1);
        const auto secondEntity = createPositionEntity(30, 40);
        world->addComponent<Velocity>(secondEntity);
        auto& updatedQuery = world->query<query::Read<Position>>();
        EXPECT_NE(oldQueryAddress, updatedQuery.getInstanceID());
        std::size_t updatedCount = 0;
        updatedQuery.forEach([&](auto& context) {
            ++updatedCount;
            const auto& position = context.template read<Position>();
            EXPECT_TRUE(
                position == (Position{10, 20}) ||
                position == (Position{30, 40})
            );
        });
        EXPECT_EQ(updatedCount, 2);
        EXPECT_TRUE(world->hasEntity(firstEntity));
        EXPECT_TRUE(world->hasEntity(secondEntity));
    }

    TEST_F(ECSQueryCacheTests, QueryUpdatesAfterRemovingComponent) {
        createVelocityEntity();
        const auto entity = createEntityWith<Position, Velocity>();
        auto& originalQuery = world->query<query::With<Position>>();
        ASSERT_EQ(countEntities<query::With<Position>>(), 1);
        const auto oldInstanceID = originalQuery.getInstanceID();
        ASSERT_TRUE(world->removeComponent<Position>(entity));
        auto& updatedQuery = world->query<query::With<Position>>();
        EXPECT_EQ(oldInstanceID, updatedQuery.getInstanceID());
        EXPECT_EQ(countEntities<query::With<Position>>(), 0);
        EXPECT_TRUE(world->hasEntity(entity));
        EXPECT_EQ(world->getComponent<Position>(entity), nullptr);
        EXPECT_NE(world->getComponent<Velocity>(entity), nullptr);
    }

    TEST_F(ECSQueryCacheTests, QueryUpdatesAfterCreatingNewArchetype) {
        createPositionEntity();
        const auto oldQueryAddress = queryInstanceID<query::With<Position>>();
        EXPECT_EQ(countEntities<query::With<Position>>(), 1);
        createEntityWith<Position, Health>();
        auto& updatedQuery = world->query<query::With<Position>>();
        EXPECT_NE(oldQueryAddress, updatedQuery.getInstanceID());
        EXPECT_EQ(countEntities<query::With<Position>>(), 2);
    }

    TEST_F(ECSQueryCacheTests, QueryDoesNotInvalidateWithoutRelevantChanges) {
        createPositionEntity();
        const auto originalInstanceID = queryInstanceID<query::With<Position>>();
        EXPECT_EQ(countEntities<query::With<Position>>(), 1);
        createVelocityEntity();
        auto& queryAfterVelocity = world->query<query::With<Position>>();
        EXPECT_EQ(originalInstanceID, queryAfterVelocity.getInstanceID());
        EXPECT_EQ(countEntities<query::With<Position>>(), 1);
        createHealthEntity();
        auto& queryAfterHealth = world->query<query::With<Position>>();
        EXPECT_EQ(originalInstanceID, queryAfterHealth.getInstanceID());
        EXPECT_EQ(countEntities<query::With<Position>>(), 1);
    }

    TEST_F(ECSQueryCacheTests, DifferentQueryInstancesHaveDifferentIDs) {
        createPositionEntity();
        createVelocityEntity();
        auto& positionQuery = world->query<query::With<Position>>();
        auto& velocityQuery = world->query<query::With<Velocity>>();
        EXPECT_NE(positionQuery.getInstanceID(), velocityQuery.getInstanceID());
    }

    TEST_F(ECSQueryCacheTests, CachedFilterTracksRowsAcrossRepeatedMigrations) {
        const auto first = createPositionEntity(11);
        const auto second = createPositionEntity(22);
        const auto third = createPositionEntity(33);
        const auto values = [&] {
            std::vector<int> result;
            world->query<query::Read<Position>, query::Without<Health>>().forEach([&](auto& ctx) {
                result.push_back(ctx.template read<Position>().x);
            });
            std::ranges::sort(result);
            return result;
        };
        ASSERT_EQ(values(), (std::vector<int>{11, 22, 33}));
        world->addComponent<Health>(second);
        EXPECT_EQ(values(), (std::vector<int>{11, 33}));
        world->addComponent<Health>(first);
        world->addComponent<Health>(third);
        EXPECT_TRUE(values().empty());
        ASSERT_TRUE(world->removeComponent<Health>(second));
        EXPECT_EQ(values(), (std::vector<int>{22}));
        ASSERT_TRUE(world->destroyEntity(second));
        EXPECT_TRUE(values().empty());
        createPositionEntity(44);
        EXPECT_EQ(values(), (std::vector<int>{44}));
    }

}