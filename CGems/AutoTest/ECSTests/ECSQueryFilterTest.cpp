//
// Created by gltex on 21.12.2026.
//

#include <gtest/gtest.h>

#include "CommonCore/ECS/ECSworld.h"

namespace cgems::ecs::world::filter_tests {
    struct Position {
        int value{};
        bool operator==(const Position&) const = default;
    };

    struct Velocity {
        int value{};
        bool operator==(const Velocity&) const = default;
    };

    struct Health {
        int value{};
        bool operator==(const Health&) const = default;
    };

    struct Name {
        int value{};
        bool operator==(const Name&) const = default;
    };

    struct Armor {
        int value{};
        bool operator==(const Armor&) const = default;
    };

    struct Mana {
        int value{};
        bool operator==(const Mana&) const = default;
    };

}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<world::filter_tests::Position> {
        static constexpr ComponentGUID ID = 9101;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::filter_tests::Velocity> {
        static constexpr ComponentGUID ID = 9102;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::filter_tests::Health> {
        static constexpr ComponentGUID ID = 9103;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::filter_tests::Name> {
        static constexpr ComponentGUID ID = 9104;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::filter_tests::Armor> {
        static constexpr ComponentGUID ID = 9105;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<world::filter_tests::Mana> {
        static constexpr ComponentGUID ID = 9106;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };
}

namespace cgems::ecs::world {
    class ECSQueryFilterTests : public testing::Test {
    protected:
        using Position = filter_tests::Position;
        using Velocity = filter_tests::Velocity;
        using Health = filter_tests::Health;
        using Name = filter_tests::Name;
        using Armor = filter_tests::Armor;
        using Mana = filter_tests::Mana;

        std::unique_ptr<CGemsECSWorld> world;

        void SetUp() override {
            this->world = CGemsECSWorldsFactory::createWorld();
            this->world->registerComponent<Position>();
            this->world->registerComponent<Velocity>();
            this->world->registerComponent<Health>();
            this->world->registerComponent<Name>();
            this->world->registerComponent<Armor>();
            this->world->registerComponent<Mana>();
        }

        template<registry::CGemsECSComponent... Components>
        entity::EntityID createEntityWith() {
            const auto entityID = this->world->createEntity();
            (this->world->addComponent<Components>(entityID), ...);
            return entityID;
        }

        template<typename... Filters>
        std::size_t countEntities() {
            auto& currentQuery = this->world->query<Filters...>();
            std::size_t entityCount = 0;
            currentQuery.forEach([&](auto&) {
                ++entityCount;
            });
            return entityCount;
        }
    };

    TEST_F(ECSQueryFilterTests, WithFiltersEntities) {
        createEntityWith<Position>();
        createEntityWith<Position, Velocity>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        createEntityWith<>();
        const auto entityCount = countEntities<query::With<Position>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, WithoutFiltersEntities) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        createEntityWith<>();
        createEntityWith<Position, Velocity>();
        const auto entityCount = countEntities<query::Without<Position>>();
        EXPECT_EQ(entityCount, 3);
    }

    TEST_F(ECSQueryFilterTests, AnyOfMatchesFirstComponent) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        const auto entityCount = countEntities<query::AnyOf<Position, Velocity>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, AnyOfMatchesLastComponent) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        const auto entityCount = countEntities<query::AnyOf<Position, Velocity>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, AnyOfMatchesMultipleComponents) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Position, Velocity>();
        createEntityWith<Health>();
        const auto entityCount = countEntities<query::AnyOf<Position, Velocity>>();
        EXPECT_EQ(entityCount, 3);
    }

    TEST_F(ECSQueryFilterTests, AnyOfDoesNotMatchWithoutComponents) {
        createEntityWith<Health>();
        createEntityWith<Name>();
        createEntityWith<Health, Name>();
        createEntityWith<>();
        const auto entityCount = countEntities<query::AnyOf<Position, Velocity>>();
        EXPECT_EQ(entityCount, 0);
    }

    TEST_F(ECSQueryFilterTests, MultipleAnyOfGroups) {
        createEntityWith<Position, Health>();
        createEntityWith<Position, Name>();
        createEntityWith<Velocity, Health>();
        createEntityWith<Velocity, Name>();
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        createEntityWith<Name>();
        const auto entityCount = countEntities<
            query::AnyOf<Position, Velocity>,
            query::AnyOf<Health, Name>
        >();
        EXPECT_EQ(entityCount, 4);
    }

    TEST_F(ECSQueryFilterTests, AnyOfGroupsRequireIndependentMatches) {
        createEntityWith<Position, Health>();
        createEntityWith<Velocity, Name>();
        createEntityWith<Position>();
        createEntityWith<Health>();
        createEntityWith<Armor>();
        const auto entityCount = countEntities<
            query::AnyOf<Position, Velocity>,
            query::AnyOf<Health, Name>
        >();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, WithAndWithoutCombined) {
        createEntityWith<Position>();
        createEntityWith<Position, Velocity>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        createEntityWith<>();
        const auto entityCount = countEntities<
            query::With<Position>,
            query::Without<Velocity>
        >();
        EXPECT_EQ(entityCount, 1);
    }

    TEST_F(ECSQueryFilterTests, WithAndAnyOfCombined) {
        createEntityWith<Position, Health>();
        createEntityWith<Position, Name>();
        createEntityWith<Position>();
        createEntityWith<Health>();
        createEntityWith<Velocity, Name>();
        const auto entityCount = countEntities<
            query::With<Position>,
            query::AnyOf<Health, Name>
        >();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, AllFilterTypesCombined) {
        createEntityWith<Position, Health, Armor, Mana>();
        createEntityWith<Position, Name, Armor, Mana>();
        createEntityWith<Position, Velocity, Health, Armor, Mana>();
        createEntityWith<Position, Armor, Mana>();
        createEntityWith<Position, Health, Mana>();
        createEntityWith<Position, Health, Armor>();
        createEntityWith<Velocity, Health, Armor, Mana>();
        const auto entityCount = countEntities<
            query::With<Position>,
            query::Without<Velocity>,
            query::AnyOf<Health, Name>,
            query::Read<Armor>,
            query::Write<Mana>
        >();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, ReadImpliesRequired) {
        createEntityWith<Position>();
        createEntityWith<Position, Velocity>();
        createEntityWith<Velocity>();
        createEntityWith<>();
        const auto entityCount = countEntities<query::Read<Position>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, WriteImpliesRequired) {
        createEntityWith<Position>();
        createEntityWith<Position, Velocity>();
        createEntityWith<Velocity>();
        createEntityWith<>();
        const auto entityCount = countEntities<query::Write<Position>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, WithAndWithoutSameComponentThrows) {
        EXPECT_THROW(
            (countEntities<
                query::With<Position>,
                query::Without<Position>
            >()),
            exc::CGemsException
        );
    }

    TEST_F(ECSQueryFilterTests, ReadAndWriteSameComponentThrows) {
        EXPECT_THROW(
            (countEntities<
                query::Read<Position>,
                query::Write<Position>
            >()),
            exc::CGemsException
        );
    }

    TEST_F(ECSQueryFilterTests, ReadAndWithoutSameComponentThrows) {
        EXPECT_THROW(
            (countEntities<query::Read<Position>, query::Without<Position>>()),
            exc::CGemsException
        );
    }

    TEST_F(ECSQueryFilterTests, WriteAndWithoutSameComponentThrows) {
        EXPECT_THROW(
            (countEntities<query::Write<Position>, query::Without<Position>>()),
            exc::CGemsException
        );
    }

    TEST_F(ECSQueryFilterTests, AnyOfWithAllComponentsExcludedThrows) {
        EXPECT_THROW(
            (countEntities<query::AnyOf<Position, Velocity>, query::Without<Position>, query::Without<Velocity>>()),
            exc::CGemsException
        );
    }

    TEST_F(ECSQueryFilterTests, AnyOfWithRequiredComponentIsValid) {
        createEntityWith<Position, Health>();
        createEntityWith<Position, Name>();
        createEntityWith<Position>();
        createEntityWith<Velocity, Health>();
        const auto entityCount = countEntities<query::With<Position>, query::AnyOf<Position, Health>>();
        EXPECT_EQ(entityCount, 3);
    }

    TEST_F(ECSQueryFilterTests, AnyOfWithPartiallyExcludedComponentsIsValid) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Health>();
        createEntityWith<Velocity, Health>();
        const auto entityCount = countEntities<query::AnyOf<Position, Velocity>, query::Without<Position>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, DuplicateWithFilterIsValid) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Position, Velocity>();
        const auto entityCount = countEntities<query::With<Position>, query::With<Position>>();
        EXPECT_EQ(entityCount, 2);
    }

    TEST_F(ECSQueryFilterTests, DuplicateAnyOfGroupsAreValid) {
        createEntityWith<Position>();
        createEntityWith<Velocity>();
        createEntityWith<Position, Velocity>();
        createEntityWith<Health>();
        const auto entityCount = countEntities<query::AnyOf<Position, Velocity>, query::AnyOf<Position, Velocity>>();
        EXPECT_EQ(entityCount, 3);
    }

    TEST_F(ECSQueryFilterTests, CombinedFiltersWriteExactlyTheMatchingRows) {
        for (int mask = 0; mask < 32; ++mask) {
            const auto id = createEntityWith<Mana>();
            world->getComponent<Mana>(id)->value = mask;
            if (mask & 1) world->addComponent<Position>(id);
            if (mask & 2) world->addComponent<Velocity>(id);
            if (mask & 4) world->addComponent<Health>(id);
            if (mask & 8) world->addComponent<Name>(id);
            if (mask & 16) world->addComponent<Armor>(id);
        }
        world->query<query::With<Position>, query::Without<Velocity>, query::AnyOf<Health, Name>, query::With<Armor>, query::Write<Mana>>().forEach([](auto& ctx) {
            ctx.template write<Mana>().value += 100;
        });
        std::vector<int> actual;
        std::vector<int> expected;
        world->query<query::Read<Mana>>().forEach([&](auto& ctx) {
            actual.push_back(ctx.template read<Mana>().value);
        });
        for (int mask = 0; mask < 32; ++mask) {
            const bool matches = mask == 21 || mask == 25 || mask == 29;
            expected.push_back(matches ? mask + 100 : mask);
        }
        std::ranges::sort(actual);
        std::ranges::sort(expected);
        EXPECT_EQ(actual, expected);
    }
}
