//
// Created by gltex on 21.12.2026.
//

#include <gtest/gtest.h>

#include <algorithm>
#include <type_traits>
#include <vector>

#include "CommonCore/ECS/ECSworld.h"

namespace cgems::ecs::world::access_tests {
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

    struct Mana {
        int value{};

        bool operator==(const Mana&) const = default;
    };

}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<world::access_tests::Position> {
        static constexpr ComponentGUID ID = 9203;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::access_tests::Velocity> {
        static constexpr ComponentGUID ID = 9201;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::access_tests::Health> {
        static constexpr ComponentGUID ID = 9204;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::access_tests::Mana> {
        static constexpr ComponentGUID ID = 9202;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

}

namespace cgems::ecs::world {
    class ECSQueryAccessTests : public testing::Test {
    protected:
        using Position = access_tests::Position;
        using Velocity = access_tests::Velocity;
        using Health = access_tests::Health;
        using Mana = access_tests::Mana;

        std::unique_ptr<CGemsECSWorld> world;

        void SetUp() override {
            this->world = CGemsECSWorldsFactory::createWorld();
            this->world->registerComponent<Position>();
            this->world->registerComponent<Velocity>();
            this->world->registerComponent<Health>();
            this->world->registerComponent<Mana>();
        }

        template<registry::CGemsECSComponent... Components>
        entity::EntityID createEntityWith() {
            const auto entityID = this->world->createEntity();
            (this->world->addComponent<Components>(entityID), ...);
            return entityID;
        }

        entity::EntityID createPositionEntity(const int x, const int y = 0) {
            const auto entityID = createEntityWith<Position>();
            auto* position = this->world->getComponent<Position>(entityID);
            position->x = x;
            position->y = y;
            return entityID;
        }

        entity::EntityID createVelocityEntity(const int x, const int y = 0) {
            const auto entityID = createEntityWith<Velocity>();
            auto* velocity = this->world->getComponent<Velocity>(entityID);
            velocity->x = x;
            velocity->y = y;
            return entityID;
        }

        entity::EntityID createPositionVelocityEntity(const int positionX, const int positionY, const int velocityX, const int velocityY) {
            const auto entityID = createEntityWith<Position, Velocity>();
            auto* position = this->world->getComponent<Position>(entityID);
            position->x = positionX;
            position->y = positionY;
            auto* velocity = this->world->getComponent<Velocity>(entityID);
            velocity->x = velocityX;
            velocity->y = velocityY;
            return entityID;
        }
    };

    TEST_F(ECSQueryAccessTests, ReadReturnsCorrectComponent) {
        const auto entityID = createPositionEntity(10, 20);
        auto& query = world->query<query::Read<Position>>();
        std::size_t entityCount = 0;
        query.forEach([&](auto& context) {
            ++entityCount;
            const auto& position = context.template read<Position>();
            EXPECT_EQ(position.x, 10);
            EXPECT_EQ(position.y, 20);
            static_assert(std::is_same_v<decltype(context.template read<Position>()), const Position&>);
        });
        EXPECT_EQ(entityCount, 1);
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSQueryAccessTests, ReadDoesNotModifyComponent) {
        const auto entityID = createPositionEntity(15, 25);
        auto& query = world->query<query::Read<Position>>();
        query.forEach([](auto& context) {
            const auto& position = context.template read<Position>();
            EXPECT_EQ(position, (Position{15, 25}));
            static_assert(std::is_const_v<std::remove_reference_t<decltype(context.template read<Position>())>>);
        });
        const auto* position = world->getComponent<Position>(entityID);
        ASSERT_NE(position, nullptr);
        EXPECT_EQ(*position, (Position{15, 25}));
    }

    TEST_F(ECSQueryAccessTests, WriteReturnsCorrectComponent) {
        createPositionEntity(10, 20);
        auto& query = world->query<query::Write<Position>>();
        std::size_t entityCount = 0;
        query.forEach([&](auto& context) {
            ++entityCount;
            auto& position = context.template write<Position>();
            EXPECT_EQ(position.x, 10);
            EXPECT_EQ(position.y, 20);
            static_assert(std::is_same_v<decltype(context.template write<Position>()), Position&>);
        });
        EXPECT_EQ(entityCount, 1);
    }

    TEST_F(ECSQueryAccessTests, WriteModifiesComponent) {
        const auto entityID = createPositionEntity(10, 20);
        auto& query = world->query<query::Write<Position>>();
        query.forEach([](auto& context) {
            auto& position = context.template write<Position>();
            position.x = 100;
            position.y = 200;
        });
        const auto* position = world->getComponent<Position>(entityID);
        ASSERT_NE(position, nullptr);
        EXPECT_EQ(position->x, 100);
        EXPECT_EQ(position->y, 200);
    }

    TEST_F(ECSQueryAccessTests, MultipleReadComponents) {
        const auto entityID = createEntityWith<Position, Velocity, Health>();
        auto* position = world->getComponent<Position>(entityID);
        auto* velocity = world->getComponent<Velocity>(entityID);
        auto* health = world->getComponent<Health>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        ASSERT_NE(health, nullptr);
        *position = {10, 20};
        *velocity = {30, 40};
        health->value = 100;
        auto& query = world->query<
            query::Read<Position>,
            query::Read<Velocity>,
            query::Read<Health>
        >();
        std::size_t entityCount = 0;
        query.forEach([&](auto& context) {
            ++entityCount;
            const auto& actualPosition = context.template read<Position>();
            const auto& actualVelocity = context.template read<Velocity>();
            const auto& actualHealth = context.template read<Health>();
            EXPECT_EQ(actualPosition, (Position{10, 20}));
            EXPECT_EQ(actualVelocity, (Velocity{30, 40}));
            EXPECT_EQ(actualHealth.value, 100);
        });
        EXPECT_EQ(entityCount, 1);
    }

    TEST_F(ECSQueryAccessTests, MultipleWriteComponents) {
        const auto entityID = createEntityWith<Position, Velocity, Health>();
        auto& query = world->query<
            query::Write<Position>,
            query::Write<Velocity>,
            query::Write<Health>
        >();
        query.forEach([](auto& context) {
            auto& position = context.template write<Position>();
            auto& velocity = context.template write<Velocity>();
            auto& health = context.template write<Health>();
            position = {10, 20};
            velocity = {30, 40};
            health.value = 100;
        });
        const auto* position = world->getComponent<Position>(entityID);
        const auto* velocity = world->getComponent<Velocity>(entityID);
        const auto* health = world->getComponent<Health>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        ASSERT_NE(health, nullptr);
        EXPECT_EQ(*position, (Position{10, 20}));
        EXPECT_EQ(*velocity, (Velocity{30, 40}));
        EXPECT_EQ(health->value, 100);
    }

    TEST_F(ECSQueryAccessTests, ReadAndWriteCombined) {
        const auto entityID = createPositionVelocityEntity(10, 20, 30, 40);
        auto& query = world->query<query::Read<Position>, query::Write<Velocity>>();
        std::size_t entityCount = 0;
        query.forEach([&](auto& context) {
            ++entityCount;
            const auto& position = context.template read<Position>();
            auto& velocity = context.template write<Velocity>();
            velocity.x += position.x;
            velocity.y += position.y;
        });
        const auto* position = world->getComponent<Position>(entityID);
        const auto* velocity = world->getComponent<Velocity>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        EXPECT_EQ(*position, (Position{10, 20}));
        EXPECT_EQ(*velocity, (Velocity{40, 60}));
        EXPECT_EQ(entityCount, 1);
    }

    TEST_F(ECSQueryAccessTests, WriteOnlyChangesTargetEntity) {
        const auto firstEntity = createPositionEntity(10, 10);
        const auto secondEntity = createPositionEntity(20, 20);
        const auto thirdEntity = createPositionEntity(30, 30);
        auto& query = world->query<query::Write<Position>>();
        query.forEach([](auto& context) {
            auto& position = context.template write<Position>();
            if (position.x == 20) {
                position.x = 999;
                position.y = 999;
            }
        });
        const auto* firstPosition = world->getComponent<Position>(firstEntity);
        const auto* secondPosition = world->getComponent<Position>(secondEntity);
        const auto* thirdPosition = world->getComponent<Position>(thirdEntity);
        ASSERT_NE(firstPosition, nullptr);
        ASSERT_NE(secondPosition, nullptr);
        ASSERT_NE(thirdPosition, nullptr);
        EXPECT_EQ(*firstPosition, (Position{10, 10}));
        EXPECT_EQ(*secondPosition, (Position{999, 999}));
        EXPECT_EQ(*thirdPosition, (Position{30, 30}));
    }

    TEST_F(ECSQueryAccessTests, ComponentValuesAreIndependent) {
        const auto firstEntity = createPositionVelocityEntity(10, 11, 100, 101);
        const auto secondEntity = createPositionVelocityEntity(20, 21, 200, 201);
        const auto thirdEntity = createPositionVelocityEntity(30, 31, 300, 301);
        auto& query = world->query<query::Read<Position>, query::Read<Velocity>>();
        std::vector<std::pair<Position, Velocity>> values;
        values.reserve(3);
        query.forEach([&](auto& context) {
            values.emplace_back(
                context.template read<Position>(),
                context.template read<Velocity>()
            );
        });
        ASSERT_EQ(values.size(), 3);
        const auto containsPair = [&](const Position& position, const Velocity& velocity) {
            return std::ranges::find(values, std::pair{position, velocity}) != values.end();
        };
        EXPECT_TRUE(containsPair({10, 11}, {100, 101}));
        EXPECT_TRUE(containsPair({20, 21}, {200, 201}));
        EXPECT_TRUE(containsPair({30, 31}, {300, 301}));
        EXPECT_TRUE(world->hasEntity(firstEntity));
        EXPECT_TRUE(world->hasEntity(secondEntity));
        EXPECT_TRUE(world->hasEntity(thirdEntity));
    }

    TEST_F(ECSQueryAccessTests, AccessOrderDoesNotDependOnComponentIDs) {
        const auto entityID = createEntityWith<Position, Velocity, Health, Mana>();
        auto* position = world->getComponent<Position>(entityID);
        auto* velocity = world->getComponent<Velocity>(entityID);
        auto* health = world->getComponent<Health>(entityID);
        auto* mana = world->getComponent<Mana>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        ASSERT_NE(health, nullptr);
        ASSERT_NE(mana, nullptr);
        *position = {10, 11};
        *velocity = {20, 21};
        health->value = 30;
        mana->value = 40;

        auto& query = world->query<
            query::Read<Health>,
            query::Read<Position>,
            query::Read<Mana>,
            query::Read<Velocity>
        >();
        std::size_t entityCount = 0;
        query.forEach([&](auto& context) {
            ++entityCount;
            const auto& actualHealth = context.template read<Health>();
            const auto& actualPosition = context.template read<Position>();
            const auto& actualMana = context.template read<Mana>();
            const auto& actualVelocity = context.template read<Velocity>();
            EXPECT_EQ(actualHealth.value, 30);
            EXPECT_EQ(actualPosition, (Position{10, 11}));
            EXPECT_EQ(actualMana.value, 40);
            EXPECT_EQ(actualVelocity, (Velocity{20, 21}));
        });
        EXPECT_EQ(entityCount, 1);
    }

    TEST_F(ECSQueryAccessTests, WriteUpdatesOnlyRowsWithBothComponents) {
        const auto excluded = createPositionEntity(5, 6);
        const auto first = createPositionEntity(5, 6);
        const auto second = createPositionEntity(7, 8);
        world->addComponent<Velocity>(first) = {3, 4};
        world->addComponent<Velocity>(second) = {-2, -3};
        world->query<query::Read<Velocity>, query::Write<Position>>().forEach([](auto& ctx) {
            const auto& velocity = ctx.template read<Velocity>();
            auto& position = ctx.template write<Position>();
            position.x += velocity.x;
            position.y += velocity.y;
        });
        for (const auto id : {excluded, first, second}) {
            ASSERT_NE(world->getComponent<Position>(id), nullptr);
        }
        EXPECT_EQ(*world->getComponent<Position>(excluded), (Position{5, 6}));
        EXPECT_EQ(*world->getComponent<Position>(first), (Position{8, 10}));
        EXPECT_EQ(*world->getComponent<Position>(second), (Position{5, 5}));
    }
}
