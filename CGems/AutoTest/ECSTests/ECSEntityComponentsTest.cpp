//
// Created by ded on 19.12.2026.
//

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <random>
#include <vector>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "CommonCore/ECS/ECSWorld.h"

namespace {
    struct Position {
        float x{};
        float y{};

        bool operator==(const Position&) const = default;
    };

    struct Velocity {
        float x{};
        float y{};

        bool operator==(const Velocity&) const = default;
    };

    struct Health {
        int value{};

        bool operator==(const Health&) const = default;
    };

    struct Name {
        std::string value;

        bool operator==(const Name&) const = default;
    };

    struct Unknown {
        std::string value;

        bool operator==(const Unknown&) const = default;
    };

    template<std::size_t Index>
    struct StressComponent {
        std::uint64_t value{};

        bool operator==(const StressComponent&) const = default;
    };
}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<Unknown> {
        static constexpr ComponentGUID ID = 2001;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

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

    template<>
    struct ComponentTraits<Health> {
        static constexpr ComponentGUID ID = 1003;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<>
    struct ComponentTraits<Name> {
        static constexpr ComponentGUID ID = 1004;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };

    template<std::size_t Index>
    struct ComponentTraits<StressComponent<Index>> {
        static constexpr ComponentGUID ID = 1'000'000ULL + Index;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS{};
    };
}

namespace cgems::ecs::world {
    class ECSEntityComponentsTests : public testing::Test {
    protected:
        static constexpr std::size_t STRESS_COMPONENT_COUNT = 64;
        static constexpr std::size_t STRESS_ENTITY_COUNT = 256;

        std::unique_ptr<CGemsECSWorld> world;

        void SetUp() override {
            this->world = CGemsECSWorldsFactory::createWorld();
            ASSERT_NE(this->world, nullptr);
            this->world->registerComponent<Position>();
            this->world->registerComponent<Velocity>();
            this->world->registerComponent<Health>();
            this->world->registerComponent<Name>();
        }

        template<std::size_t... Indices>
        void registerStressComponents(std::index_sequence<Indices...>) {
            (this->world->registerComponent<StressComponent<Indices>>(), ...);
        }

        template<std::size_t... Indices>
        void addStressComponents(const entity::EntityID& entityID, std::index_sequence<Indices...>) {
            ((this->world->addComponent<StressComponent<Indices>>(entityID).value = static_cast<std::uint64_t>(Indices + 1)), ...);
        }

        template<std::size_t... Indices>
        void expectStressComponents(const entity::EntityID& entityID, std::index_sequence<Indices...>) {
            (
                [&] {
                    const auto* component =this->world->getComponent<StressComponent<Indices>>(entityID);
                    ASSERT_NE(component, nullptr);
                    EXPECT_EQ(component->value, Indices + 1);
                }(), ...
            );
        }

        template<std::size_t... Indices>
        void removeOddStressComponents(const entity::EntityID& entityID, std::index_sequence<Indices...>) {
            (
                [&] {
                    if constexpr (Indices % 2 == 1) {
                        EXPECT_TRUE(this->world->removeComponent<StressComponent<Indices>>(entityID));
                    }
                }(), ...
            );
        }

        template<std::size_t... Indices>
        void expectStressComponentsAfterRemoval(const entity::EntityID& entityID, std::index_sequence<Indices...>) {
            (
                [&] {
                    const auto* component = this->world->getComponent<StressComponent<Indices>>(entityID);
                    if constexpr (Indices % 2 == 0) {
                        ASSERT_NE(component, nullptr);
                        EXPECT_EQ(component->value, Indices + 1);
                    } else {
                        EXPECT_EQ(component, nullptr);
                    }
                }(), ...
            );
        }
    };

    TEST_F(ECSEntityComponentsTests, AddPositionComponent) {
        const auto entityID = world->createEntity();
        auto& [x, y] = world->addComponent<Position>(entityID);
        x = 10.0f;
        y = 20.0f;
        const auto* result = world->getComponent<Position>(entityID);
        ASSERT_NE(result, nullptr);
        EXPECT_FLOAT_EQ(result->x, 10.0f);
        EXPECT_FLOAT_EQ(result->y, 20.0f);
    }

    TEST_F(ECSEntityComponentsTests, AddDifferentComponentsToEntity) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {1.0f, 2.0f};
        world->addComponent<Health>(entityID) = {100};
        world->addComponent<Name>(entityID) = {"Player"};
        const auto* position = world->getComponent<Position>(entityID);
        const auto* velocity = world->getComponent<Velocity>(entityID);
        const auto* health = world->getComponent<Health>(entityID);
        const auto* name = world->getComponent<Name>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        ASSERT_NE(health, nullptr);
        ASSERT_NE(name, nullptr);
        EXPECT_EQ(*position, (Position{.x = 10.0f, .y = 20.0f}));
        EXPECT_EQ(*velocity, (Velocity{.x = 1.0f, .y = 2.0f}));
        EXPECT_EQ(*health, (Health{100}));
        EXPECT_EQ(*name, (Name{"Player"}));
    }

    TEST_F(ECSEntityComponentsTests, AddUnknownComponent) {
        const auto entityID = world->createEntity();
        EXPECT_THROW(world->addComponent<Unknown>(entityID), std::runtime_error);
    }

    TEST_F(ECSEntityComponentsTests, AddComponentsDoesNotChangeEntityID) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID);
        world->addComponent<Velocity>(entityID);
        world->addComponent<Health>(entityID);
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSEntityComponentsTests, AddComponentsToDifferentEntities) {
        const auto firstEntity = world->createEntity();
        const auto secondEntity = world->createEntity();
        world->addComponent<Position>(firstEntity) = {1.0f, 2.0f};
        world->addComponent<Position>(secondEntity) = {3.0f, 4.0f};
        const auto* firstPosition = world->getComponent<Position>(firstEntity);
        const auto* secondPosition = world->getComponent<Position>(secondEntity);
        ASSERT_NE(firstPosition, nullptr);
        ASSERT_NE(secondPosition, nullptr);
        EXPECT_EQ(*firstPosition, (Position{.x = 1.0f, .y = 2.0f}));
        EXPECT_EQ(*secondPosition, (Position{.x = 3.0f, .y = 4.0f}));
    }

    TEST_F(ECSEntityComponentsTests, ComponentsAreIndependentBetweenEntities) {
        const auto firstEntity = world->createEntity();
        const auto secondEntity = world->createEntity();
        world->addComponent<Health>(firstEntity) = {100};
        world->addComponent<Health>(secondEntity) = {50};
        world->getComponent<Health>(firstEntity)->value = 200;
        EXPECT_EQ(world->getComponent<Health>(firstEntity)->value, 200);
        EXPECT_EQ(world->getComponent<Health>(secondEntity)->value, 50);
    }

    TEST_F(ECSEntityComponentsTests, GetMissingComponentReturnsNullptr) {
        const auto entityID = world->createEntity();
        EXPECT_EQ(world->getComponent<Position>(entityID), nullptr);
        EXPECT_EQ(world->getComponent<Velocity>(entityID), nullptr);
        EXPECT_EQ(world->getComponent<Health>(entityID), nullptr);
        EXPECT_EQ(world->getComponent<Name>(entityID), nullptr);
    }

    TEST_F(ECSEntityComponentsTests, GetComponentAfterMultipleMigrations) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {3.0f, 4.0f};
        world->addComponent<Health>(entityID) = {100};
        world->addComponent<Name>(entityID) = {"Player"};
        world->addComponent<Position>(entityID).x = 50.0f;
        const auto* position = world->getComponent<Position>(entityID);
        const auto* velocity = world->getComponent<Velocity>(entityID);
        const auto* health = world->getComponent<Health>(entityID);
        const auto* name = world->getComponent<Name>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        ASSERT_NE(health, nullptr);
        ASSERT_NE(name, nullptr);
        EXPECT_FLOAT_EQ(position->x, 50.0f);
        EXPECT_FLOAT_EQ(position->y, 20.0f);
        EXPECT_EQ(*velocity, (Velocity{3.0f, 4.0f}));
        EXPECT_EQ(*health, (Health{100}));
        EXPECT_EQ(*name, (Name{"Player"}));
    }

    TEST_F(ECSEntityComponentsTests, RemovePositionComponent) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        ASSERT_NE(world->getComponent<Position>(entityID), nullptr);
        EXPECT_TRUE(world->removeComponent<Position>(entityID));
        EXPECT_EQ(world->getComponent<Position>(entityID), nullptr);
    }

    TEST_F(ECSEntityComponentsTests, RemoveComponentPreservesOtherComponents) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {1.0f, 2.0f};
        world->addComponent<Health>(entityID) = {100};
        ASSERT_TRUE(world->removeComponent<Velocity>(entityID));
        EXPECT_EQ(world->getComponent<Velocity>(entityID), nullptr);
        const auto* position = world->getComponent<Position>(entityID);
        const auto* health = world->getComponent<Health>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(health, nullptr);
        EXPECT_EQ(*position, (Position{10.0f, 20.0f}));
        EXPECT_EQ(*health, (Health{100}));
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSEntityComponentsTests, RemoveMissingComponentReturnsFalse) {
        const auto entityID = world->createEntity();
        EXPECT_FALSE(world->removeComponent<Position>(entityID));
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSEntityComponentsTests, RemoveComponentTwice) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID);
        EXPECT_TRUE(world->removeComponent<Position>(entityID));
        EXPECT_FALSE(world->removeComponent<Position>(entityID));
        EXPECT_EQ(world->getComponent<Position>(entityID), nullptr);
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSEntityComponentsTests, RemoveAllComponentsKeepsEntityAlive) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID);
        world->addComponent<Velocity>(entityID);
        world->addComponent<Health>(entityID);
        world->addComponent<Name>(entityID);
        EXPECT_TRUE(world->removeComponent<Position>(entityID));
        EXPECT_TRUE(world->removeComponent<Velocity>(entityID));
        EXPECT_TRUE(world->removeComponent<Health>(entityID));
        EXPECT_TRUE(world->removeComponent<Name>(entityID));
        EXPECT_TRUE(world->hasEntity(entityID));
        EXPECT_EQ(world->getComponent<Position>(entityID), nullptr);
        EXPECT_EQ(world->getComponent<Velocity>(entityID), nullptr);
        EXPECT_EQ(world->getComponent<Health>(entityID), nullptr);
        EXPECT_EQ(world->getComponent<Name>(entityID), nullptr);
    }

    TEST_F(ECSEntityComponentsTests, AddComponentAgainAfterRemoval) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        ASSERT_TRUE(world->removeComponent<Position>(entityID));
        world->addComponent<Position>(entityID) = {30.0f, 40.0f};
        const auto* position = world->getComponent<Position>(entityID);
        ASSERT_NE(position, nullptr);
        EXPECT_EQ(*position, (Position{30.0f, 40.0f}));
    }

    TEST_F(ECSEntityComponentsTests, RemoveAndReAddDoesNotLoseOtherComponents) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID) = {10.0f, 20.0f};
        world->addComponent<Velocity>(entityID) = {1.0f, 2.0f};
        world->addComponent<Health>(entityID) = {100};
        ASSERT_TRUE(world->removeComponent<Velocity>(entityID));
        world->addComponent<Velocity>(entityID) = {5.0f, 6.0f};
        EXPECT_EQ(world->getComponent<Position>(entityID), &world->getComponent<Position>(entityID)[0]);
        const auto* position = world->getComponent<Position>(entityID);
        const auto* velocity = world->getComponent<Velocity>(entityID);
        const auto* health = world->getComponent<Health>(entityID);
        ASSERT_NE(position, nullptr);
        ASSERT_NE(velocity, nullptr);
        ASSERT_NE(health, nullptr);
        EXPECT_EQ(*position, (Position{10.0f, 20.0f}));
        EXPECT_EQ(*velocity, (Velocity{5.0f, 6.0f}));
        EXPECT_EQ(*health, (Health{100}));
    }

    TEST_F(ECSEntityComponentsTests, GetComponentFromDestroyedEntityThrows) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID);
        ASSERT_TRUE(world->destroyEntity(entityID));
        EXPECT_THROW(world->getComponent<Position>(entityID), std::runtime_error);
    }

    TEST_F(ECSEntityComponentsTests, RemoveComponentFromDestroyedEntityThrows) {
        const auto entityID = world->createEntity();
        world->addComponent<Position>(entityID);
        ASSERT_TRUE(world->destroyEntity(entityID));
        EXPECT_THROW(world->removeComponent<Position>(entityID), std::runtime_error);
    }

    TEST_F(ECSEntityComponentsTests, ComponentsOfOtherEntitiesSurviveDestroy) {
        const auto firstEntity = world->createEntity();
        const auto secondEntity = world->createEntity();
        world->addComponent<Position>(firstEntity) = {.x = 1.0f, .y = 2.0f};
        world->addComponent<Position>(secondEntity) = {.x = 3.0f, .y = 4.0f};
        ASSERT_TRUE(world->destroyEntity(firstEntity));
        EXPECT_THROW(world->getComponent<Position>(firstEntity), std::runtime_error);
        const auto* secondPosition = world->getComponent<Position>(secondEntity);
        ASSERT_NE(secondPosition, nullptr);
        EXPECT_EQ(*secondPosition, (Position{.x = 3.0f, .y = 4.0f}));
    }

    TEST_F(ECSEntityComponentsTests, AddComponentsToManyEntities) {
        std::vector<entity::EntityID> entities;
        entities.reserve(STRESS_ENTITY_COUNT);
        for (std::size_t i = 0; i < STRESS_ENTITY_COUNT; ++i) {
            entities.emplace_back(world->createEntity());
        }
        for (std::size_t i = 0; i < entities.size(); ++i) {
            world->addComponent<Position>(entities[i]) =
            {
                .x = static_cast<float>(i),
                .y = static_cast<float>(i * 2)
            };
            world->addComponent<Velocity>(entities[i]) = {
                static_cast<float>(i + 1),
                static_cast<float>(i + 2)
            };
        }

        for (std::size_t i = 0; i < entities.size(); ++i) {
            const auto* position = world->getComponent<Position>(entities[i]);
            const auto* velocity = world->getComponent<Velocity>(entities[i]);
            ASSERT_NE(position, nullptr);
            ASSERT_NE(velocity, nullptr);
            EXPECT_FLOAT_EQ(position->x, static_cast<float>(i));
            EXPECT_FLOAT_EQ(position->y, static_cast<float>(i * 2));
            EXPECT_FLOAT_EQ(velocity->x, static_cast<float>(i + 1));
            EXPECT_FLOAT_EQ(velocity->y, static_cast<float>(i + 2));
        }
    }

    TEST_F(ECSEntityComponentsTests, RemoveComponentsFromManyEntities) {
        std::vector<entity::EntityID> entities;
        entities.reserve(STRESS_ENTITY_COUNT);
        for (std::size_t i = 0; i < STRESS_ENTITY_COUNT; ++i) {
            const auto entityID = world->createEntity();
            world->addComponent<Position>(entityID) = {
                .x = static_cast<float>(i),
                .y = static_cast<float>(i)
            };
            world->addComponent<Velocity>(entityID) = {1.0f, 1.0f};
            entities.emplace_back(entityID);
        }
        for (std::size_t i = 0; i < entities.size(); ++i) {
            if (i % 2 == 0) {
                EXPECT_TRUE(world->removeComponent<Velocity>(entities[i]));
            }
        }

        for (std::size_t i = 0; i < entities.size(); ++i) {
            const auto* position = world->getComponent<Position>(entities[i]);
            const auto* velocity = world->getComponent<Velocity>(entities[i]);
            ASSERT_NE(position, nullptr);
            if (i % 2 == 0) {
                EXPECT_EQ(velocity, nullptr);
            } else {
                EXPECT_NE(velocity, nullptr);
            }
        }
    }

    TEST_F(ECSEntityComponentsTests, AddManyDifferentComponentTypes) {
        constexpr auto sequence = std::make_index_sequence<STRESS_COMPONENT_COUNT>{};
        registerStressComponents(sequence);
        const auto entityID = world->createEntity();
        addStressComponents(entityID, sequence);
        expectStressComponents(entityID, sequence);
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSEntityComponentsTests, RemoveManyDifferentComponentTypes) {
        constexpr auto sequence = std::make_index_sequence<STRESS_COMPONENT_COUNT>{};
        registerStressComponents(sequence);
        const auto entityID = world->createEntity();
        addStressComponents(entityID, sequence);
        removeOddStressComponents(entityID, sequence);
        expectStressComponentsAfterRemoval(entityID, sequence);
        EXPECT_TRUE(world->hasEntity(entityID));
    }

    TEST_F(ECSEntityComponentsTests, AddAndRemoveManyComponentTypesRepeatedly) {
        constexpr auto sequence = std::make_index_sequence<STRESS_COMPONENT_COUNT>{};
        registerStressComponents(sequence);
        const auto entityID = world->createEntity();
        for (std::size_t iteration = 0; iteration < 5; ++iteration) {
            addStressComponents(entityID, sequence);
            expectStressComponents(entityID, sequence);
            removeOddStressComponents(entityID, sequence);
            expectStressComponentsAfterRemoval(entityID, sequence);
            [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
                (
                    [&] {
                        if constexpr (Indices % 2 == 0) {
                            EXPECT_TRUE(world->removeComponent<StressComponent<Indices>>(entityID));
                        }
                    }(), ...
                );
            }(sequence);
            [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
                ([&] { EXPECT_EQ(world->getComponent<StressComponent<Indices>>(entityID), nullptr) << Indices; }(), ...);
            }(sequence);
            EXPECT_TRUE(world->hasEntity(entityID));
        }
    }

    TEST_F(ECSEntityComponentsTests, MigrationAndSwapRemovalPreserveStringOwnership) {
        std::vector<entity::EntityID> ids;
        for (int i = 0; i < 40; ++i) {
            const auto id = world->createEntity();
            ids.push_back(id);
            world->addComponent<Name>(id).value = std::string(200, 'a') + std::to_string(i);
            world->addComponent<Health>(id).value = 100 + i;
        }
        for (int i = 0; i < 40; ++i) {
            if (i % 3 == 0) {
                ASSERT_TRUE(world->destroyEntity(ids[i]));
            } else if (i % 3 == 1) {
                ASSERT_TRUE(world->removeComponent<Health>(ids[i]));
                world->addComponent<Velocity>(ids[i]);
            }
        }
        for (int i = 0; i < 40; ++i) {
            SCOPED_TRACE(i);
            const auto id = ids[i];
            ASSERT_EQ(world->hasEntity(id), i % 3 != 0);
            if (i % 3 == 0) continue;
            const auto* name = world->getComponent<Name>(id);
            ASSERT_NE(name, nullptr);
            EXPECT_EQ(name->value, std::string(200, 'a') + std::to_string(i));
            const auto* health = world->getComponent<Health>(id);
            ASSERT_EQ(health != nullptr, i % 3 == 2);
            if (health) EXPECT_EQ(health->value, 100 + i);
            EXPECT_EQ(world->getComponent<Velocity>(id) != nullptr, i % 3 == 1);
        }
    }

    TEST_F(ECSEntityComponentsTests, StaleAndForeignHandlesCannotMutateReplacement) {
        const auto stale = world->createEntity();
        ASSERT_TRUE(world->destroyEntity(stale));
        const auto current = world->createEntity();
        auto other = CGemsECSWorldsFactory::createWorld();
        const auto foreign = other->createEntity();
        world->addComponent<Health>(current).value = 123;
        for (const auto invalid : {stale, foreign}) {
            EXPECT_THROW(world->getComponent<Health>(invalid), exc::CGemsException);
            EXPECT_THROW(world->removeComponent<Health>(invalid), exc::CGemsException);
            EXPECT_THROW(world->addComponent<Velocity>(invalid), exc::CGemsException);
            EXPECT_FALSE(world->destroyEntity(invalid));
            ASSERT_NE(world->getComponent<Health>(current), nullptr);
            EXPECT_EQ(world->getComponent<Health>(current)->value, 123);
            EXPECT_EQ(world->getComponent<Velocity>(current), nullptr);
        }
    }

    TEST_F(ECSEntityComponentsTests, SeededOperationsMatchIndependentWorldModel) {
        struct Row {
            entity::EntityID id;
            std::optional<int> health;
            bool moving{};
        };
        std::vector<Row> rows;
        std::mt19937 random(0x5EED);
        for (int step = 0; step < 1500; ++step) {
            SCOPED_TRACE(step);
            if (rows.empty() || (rows.size() < 48 && random() % 5 == 0)) {
                rows.push_back({world->createEntity(), std::nullopt, false});
            } else {
                const auto index = random() % rows.size();
                auto& row = rows[index];
                switch (random() % 5) {
                case 0:
                    ASSERT_TRUE(world->destroyEntity(row.id));
                    rows.erase(rows.begin() + index);
                    break;
                case 1:
                    world->addComponent<Health>(row.id).value = step;
                    row.health = step;
                    break;
                case 2:
                    ASSERT_EQ(world->removeComponent<Health>(row.id), row.health.has_value());
                    row.health.reset();
                    break;
                case 3:
                    if (row.moving) {
                        ASSERT_TRUE(world->removeComponent<Velocity>(row.id));
                    } else {
                        world->addComponent<Velocity>(row.id);
                    }
                    row.moving = !row.moving;
                    break;
                case 4:
                    world->query<query::With<Velocity>, query::Write<Health>>().forEach([](auto& ctx) {
                        ++ctx.template write<Health>().value;
                    });
                    for (auto& expected : rows) {
                        if (expected.health && expected.moving) ++*expected.health;
                    }
                    break;
                }
            }
            const auto& view = *world;
            std::size_t total = 0;
            world->query<>().forEach([&](auto&) { ++total; });
            ASSERT_EQ(total, rows.size());
            std::vector<int> expected;
            for (const auto& row : rows) {
                ASSERT_TRUE(view.hasEntity(row.id));
                const auto* hp = view.getComponent<Health>(row.id);
                ASSERT_EQ(hp != nullptr, row.health.has_value());
                ASSERT_EQ(view.getComponent<Velocity>(row.id) != nullptr, row.moving);
                if (hp) {
                    ASSERT_EQ(hp->value, *row.health);
                    if (!row.moving) expected.push_back(*row.health);
                }
            }
            std::vector<int> actual;
            world->query<query::Without<Velocity>, query::Read<Health>>().forEach([&](auto& ctx) {
                actual.push_back(ctx.template read<Health>().value);
            });
            std::ranges::sort(expected);
            std::ranges::sort(actual);
            ASSERT_EQ(actual, expected);
        }
    }
}
