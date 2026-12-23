//
// Created by gltex on 20.12.2026.
//

#include "CommonCore/ECS/ECSComponent.h"
#include "CommonCore/ECS/ECSWorld.h"
#include "gtest/gtest.h"

namespace cgems::ecs::world::query_tests {
    struct Position {
        int x{};
        bool operator==(const Position&) const = default;
    };

    struct Velocity {
        int x{};
        bool operator==(const Velocity&) const = default;
    };

}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<world::query_tests::Position> {
        static constexpr ComponentGUID ID = 9001;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::query_tests::Velocity> {
        static constexpr ComponentGUID ID = 9002;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

}

namespace cgems::ecs::world {
    class ECSQueryTests : public testing::Test {
    protected:
        std::unique_ptr<CGemsECSWorld> world;

        void SetUp() override {
            this->world = CGemsECSWorldsFactory::createWorld();
            this->world->registerComponent<query_tests::Position>();
            this->world->registerComponent<query_tests::Velocity>();
        }

        [[nodiscard]] entity::EntityID createEntity() {
            return this->world->createEntity();
        }

        [[nodiscard]] entity::EntityID createPositionEntity(const int x) {
            const auto entityID = this->createEntity();
            this->world->addComponent<query_tests::Position>(entityID).x = x;
            return entityID;
        }

        [[nodiscard]] entity::EntityID createVelocityEntity(const int x) {
            const auto entityID = this->createEntity();
            this->world->addComponent<query_tests::Velocity>(entityID).x = x;
            return entityID;
        }

        [[nodiscard]] entity::EntityID createPositionVelocityEntity(const int position, const int velocity) {
            const auto entityID = this->createPositionEntity(position);
            this->world->addComponent<query_tests::Velocity>(entityID).x = velocity;
            return entityID;
        }
    };

    TEST_F(ECSQueryTests, EmptyWorldReturnsNoEntities) {
        auto& query = world->query<>();
        std::size_t entityCount = 0;
        query.forEach([&](auto&) {
            ++entityCount;
        });
        EXPECT_EQ(entityCount, 0);
    }

    TEST_F(ECSQueryTests, SingleEntity) {
        const auto entityID = createEntity();
        ASSERT_TRUE(world->hasEntity(entityID));
        auto& query = world->query<>();
        std::size_t entityCount = 0;
        query.forEach([&](auto&) {
            ++entityCount;
        });
        EXPECT_EQ(entityCount, 1);
    }

    TEST_F(ECSQueryTests, MultipleEntities) {
        constexpr std::size_t ENTITY_COUNT = 100;
        std::vector<entity::EntityID> entities;
        entities.reserve(ENTITY_COUNT);
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            entities.emplace_back(createEntity());
        }
        auto& query = world->query<>();
        std::size_t entityCount = 0;
        query.forEach([&](auto&) {
            ++entityCount;
        });
        EXPECT_EQ(entityCount, ENTITY_COUNT);
        for (const auto& entityID : entities) {
            EXPECT_TRUE(world->hasEntity(entityID));
        }
    }

    TEST_F(ECSQueryTests, EntitiesFromDifferentArchetypes) {
        constexpr std::size_t POSITION_COUNT = 10;
        constexpr std::size_t VELOCITY_COUNT = 15;
        constexpr std::size_t POSITION_VELOCITY_COUNT = 20;
        constexpr std::size_t EMPTY_COUNT = 5;
        for (std::size_t i = 0; i < POSITION_COUNT; ++i) {
            createPositionEntity(static_cast<int>(i));
        }
        for (std::size_t i = 0; i < VELOCITY_COUNT; ++i) {
            createVelocityEntity(static_cast<int>(i));
        }
        for (std::size_t i = 0; i < POSITION_VELOCITY_COUNT; ++i) {
            createPositionVelocityEntity(static_cast<int>(i), static_cast<int>(i * 10));
        }
        for (std::size_t i = 0; i < EMPTY_COUNT; ++i) {
            createEntity();
        }
        auto& query = world->query<>();
        std::size_t entityCount = 0;
        query.forEach([&](auto&) {
            ++entityCount;
        });
        constexpr std::size_t EXPECTED_COUNT =
            POSITION_COUNT +
            VELOCITY_COUNT +
            POSITION_VELOCITY_COUNT +
            EMPTY_COUNT;
        EXPECT_EQ(entityCount, EXPECTED_COUNT);
    }

    TEST_F(ECSQueryTests, EmptyArchetypeIsIgnored) {
        constexpr std::size_t ENTITY_COUNT = 10;
        std::vector<entity::EntityID> entities;
        entities.reserve(ENTITY_COUNT);
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            entities.emplace_back(createPositionEntity(static_cast<int>(i)));
        }
        for (const auto& entityID : entities) {
            ASSERT_TRUE(world->destroyEntity(entityID));
            EXPECT_FALSE(world->hasEntity(entityID));
        }
        constexpr std::size_t VELOCITY_COUNT = 5;
        for (std::size_t i = 0; i < VELOCITY_COUNT; ++i) {
            createVelocityEntity(static_cast<int>(i));
        }
        auto& query = world->query<>();
        std::size_t entityCount = 0;
        query.forEach([&](auto&) {
            ++entityCount;
        });
        EXPECT_EQ(entityCount, VELOCITY_COUNT);
    }

    TEST_F(ECSQueryTests, QueryDoesNotModifyEntities) {
        constexpr std::size_t ENTITY_COUNT = 100;
        std::vector<entity::EntityID> entities;
        entities.reserve(ENTITY_COUNT);
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            entities.emplace_back(
                createPositionVelocityEntity(static_cast<int>(i), static_cast<int>(i * 10))
            );
        }
        auto& query = world->query<>();
        std::size_t processedCount = 0;
        query.forEach([&](auto&) {
            ++processedCount;
        });
        EXPECT_EQ(processedCount, ENTITY_COUNT);
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            const auto& entityID = entities[i];
            ASSERT_TRUE(world->hasEntity(entityID));
            const auto* position = world->getComponent<query_tests::Position>(entityID);
            const auto* velocity = world->getComponent<query_tests::Velocity>(entityID);
            ASSERT_NE(position, nullptr);
            ASSERT_NE(velocity, nullptr);
            EXPECT_EQ(position->x, static_cast<int>(i));
            EXPECT_EQ(velocity->x, static_cast<int>(i * 10));
        }
    }

    TEST_F(ECSQueryTests, QueryReturnsEachEntityOnce) {
        constexpr std::size_t ENTITY_COUNT = 100;
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            createPositionEntity(static_cast<int>(i));
        }
        auto& query = world->query<query::Read<query_tests::Position>>();
        std::vector<int> processedValues;
        processedValues.reserve(ENTITY_COUNT);
        query.forEach([&](auto& context) {
            processedValues.emplace_back(
                context.template read<query_tests::Position>().x
            );
        });
        ASSERT_EQ(processedValues.size(), ENTITY_COUNT);
        std::ranges::sort(processedValues);
        for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
            EXPECT_EQ(processedValues[i], static_cast<int>(i));
        }
    }

    TEST_F(ECSQueryTests, ExceptionLeavesQueryAndWorldUsable) {
        const auto first = createPositionEntity(10);
        createPositionEntity(20);
        struct StopIteration {};
        auto& current = world->query<query::Read<query_tests::Position>>();
        ASSERT_THROW(current.forEach([](auto&) { throw StopIteration{}; }), StopIteration);
        std::vector<int> values;
        current.forEach([&](auto& ctx) { values.push_back(ctx.template read<query_tests::Position>().x); });
        std::ranges::sort(values);
        EXPECT_EQ(values, (std::vector<int>{10, 20}));
        ASSERT_TRUE(world->destroyEntity(first));
        EXPECT_NO_THROW(world->createEntity());
    }

}