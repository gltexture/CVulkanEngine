//
// Created by gltex on 19.12.2026.
//


#include <random>
#include <gtest/gtest.h>

#include <ranges>
#include <vector>
#include "CommonCore/ECS/ECSWorld.h"

using namespace cgems::ecs;

namespace {
    class ECSWorldTests : public testing::Test {
    protected:
        std::unique_ptr<world::CGemsECSWorld> world = world::CGemsECSWorldsFactory::createWorld();
    };
}

TEST_F(ECSWorldTests, CreateEntity) {
    const auto entityID = world->createEntity();
    EXPECT_TRUE(world->hasEntity(entityID));
}

TEST_F(ECSWorldTests, CreateMultipleEntities) {
    const auto firstEntity = world->createEntity();
    const auto secondEntity = world->createEntity();
    const auto thirdEntity = world->createEntity();
    EXPECT_TRUE(world->hasEntity(firstEntity));
    EXPECT_TRUE(world->hasEntity(secondEntity));
    EXPECT_TRUE(world->hasEntity(thirdEntity));
    EXPECT_NE(firstEntity, secondEntity);
    EXPECT_NE(firstEntity, thirdEntity);
    EXPECT_NE(secondEntity, thirdEntity);
}

TEST_F(ECSWorldTests, CreatedEntitiesAreValid) {
    for (std::size_t i = 0; i < 1000; ++i) {
        const auto entityID = world->createEntity();
        EXPECT_TRUE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, DestroyEntity) {
    const auto entityID = world->createEntity();
    ASSERT_TRUE(world->hasEntity(entityID));
    EXPECT_TRUE(world->destroyEntity(entityID));
    EXPECT_FALSE(world->hasEntity(entityID));
}

TEST_F(ECSWorldTests, DestroyEntityTwice) {
    const auto entityID = world->createEntity();
    ASSERT_TRUE(world->destroyEntity(entityID));
    EXPECT_FALSE(world->destroyEntity(entityID));
    EXPECT_FALSE(world->hasEntity(entityID));
}

TEST_F(ECSWorldTests, DestroyOneEntityDoesNotAffectOthers) {
    const auto firstEntity = world->createEntity();
    const auto secondEntity = world->createEntity();
    const auto thirdEntity = world->createEntity();
    ASSERT_TRUE(world->destroyEntity(secondEntity));
    EXPECT_TRUE(world->hasEntity(firstEntity));
    EXPECT_FALSE(world->hasEntity(secondEntity));
    EXPECT_TRUE(world->hasEntity(thirdEntity));
}

TEST_F(ECSWorldTests, DestroyAllEntities) {
    std::vector<entity::EntityID> entities;
    for (std::size_t i = 0; i < 100; ++i) {
        entities.emplace_back(world->createEntity());
    }
    for (const auto& entityID : entities) {
        ASSERT_TRUE(world->destroyEntity(entityID));
    }
    for (const auto& entityID : entities) {
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, DestroyedEntityIDIsInvalid) {
    const auto entityID = world->createEntity();
    ASSERT_TRUE(world->destroyEntity(entityID));
    EXPECT_FALSE(world->hasEntity(entityID));
}

TEST_F(ECSWorldTests, OldEntityIDDoesNotBecomeValidAfterReuse) {
    const auto oldEntityID = world->createEntity();
    ASSERT_TRUE(world->destroyEntity(oldEntityID));
    const auto newEntityID = world->createEntity();
    EXPECT_TRUE(world->hasEntity(newEntityID));
    EXPECT_FALSE(world->hasEntity(oldEntityID));
    EXPECT_NE(oldEntityID, newEntityID);
}

TEST_F(ECSWorldTests, DestroyingOldEntityDoesNotDestroyReusedEntity) {
    const auto oldEntityID = world->createEntity();
    ASSERT_TRUE(world->destroyEntity(oldEntityID));
    const auto newEntityID = world->createEntity();
    EXPECT_FALSE(world->destroyEntity(oldEntityID));
    EXPECT_TRUE(world->hasEntity(newEntityID));
}

TEST_F(ECSWorldTests, RepeatedCreateDestroy) {
    for (std::size_t i = 0; i < 1000; ++i) {
        const auto entityID = world->createEntity();
        ASSERT_TRUE(world->hasEntity(entityID));
        ASSERT_TRUE(world->destroyEntity(entityID));
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, WorldHasAnID) {
    const auto id = world->worldID();
    EXPECT_EQ(id, world->worldID());
}

TEST_F(ECSWorldTests, FactoryCreatesDifferentWorldIDs) {
    const auto firstWorld = world::CGemsECSWorldsFactory::createWorld();
    const auto secondWorld = world::CGemsECSWorldsFactory::createWorld();
    ASSERT_NE(firstWorld, nullptr);
    ASSERT_NE(secondWorld, nullptr);
    EXPECT_NE(firstWorld->worldID(), secondWorld->worldID());
}

TEST_F(ECSWorldTests, EntitiesFromDifferentFactoryWorldsAreIsolated) {
    const auto firstWorld = world::CGemsECSWorldsFactory::createWorld();
    const auto secondWorld = world::CGemsECSWorldsFactory::createWorld();
    ASSERT_NE(firstWorld, nullptr);
    ASSERT_NE(secondWorld, nullptr);
    const auto firstEntity = firstWorld->createEntity();
    const auto secondEntity = secondWorld->createEntity();
    EXPECT_TRUE(firstWorld->hasEntity(firstEntity));
    EXPECT_TRUE(secondWorld->hasEntity(secondEntity));
    EXPECT_FALSE(firstWorld->hasEntity(secondEntity));
    EXPECT_FALSE(secondWorld->hasEntity(firstEntity));
}

TEST_F(ECSWorldTests, StressCreate100000Entities) {
    constexpr std::size_t ENTITY_COUNT = 100000;
    std::vector<entity::EntityID> entities;
    entities.reserve(ENTITY_COUNT);
    for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
        entities.emplace_back(world->createEntity());
    }
    ASSERT_EQ(entities.size(), ENTITY_COUNT);
    for (const auto& entityID : entities) {
        EXPECT_TRUE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, StressCreateAndDestroy100000Entities) {
    constexpr std::size_t ENTITY_COUNT = 100000;
    std::vector<entity::EntityID> entities;
    entities.reserve(ENTITY_COUNT);
    for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
        entities.emplace_back(world->createEntity());
    }
    for (const auto& entityID : entities) {
        ASSERT_TRUE(world->destroyEntity(entityID));
    }
    for (const auto& entityID : entities) {
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, StressRepeatedCreateDestroySameIndex) {
    constexpr std::size_t ITERATIONS = 100000;
    std::vector<entity::EntityID> oldEntities;
    oldEntities.reserve(ITERATIONS);
    for (std::size_t i = 0; i < ITERATIONS; ++i) {
        const auto entityID = world->createEntity();
        ASSERT_TRUE(world->hasEntity(entityID));
        oldEntities.emplace_back(entityID);
        ASSERT_TRUE(world->destroyEntity(entityID));
        EXPECT_FALSE(world->hasEntity(entityID));
    }
    for (const auto& entityID : oldEntities) {
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, StressRandomizedCreateDestroy) {
    constexpr std::size_t ITERATIONS = 100000;
    std::mt19937_64 randomEngine(42);
    std::vector<entity::EntityID> activeEntities;
    std::vector<entity::EntityID> destroyedEntities;
    for (std::size_t i = 0; i < ITERATIONS; ++i) {
        if (const bool shouldCreate = activeEntities.empty() || (randomEngine() % 100 < 60)) {
            const auto entityID = world->createEntity();
            ASSERT_TRUE(world->hasEntity(entityID));
            activeEntities.emplace_back(entityID);
        } else {
            const auto index =randomEngine() % activeEntities.size();
            const auto entityID = activeEntities[index];

            ASSERT_TRUE(world->destroyEntity(entityID));
            EXPECT_FALSE(world->hasEntity(entityID));
            destroyedEntities.emplace_back(entityID);
            activeEntities[index] = activeEntities.back();
            activeEntities.pop_back();
        }
        for (const auto& entityID : activeEntities) {
            ASSERT_TRUE(world->hasEntity(entityID));
        }
    }
    for (const auto& entityID : destroyedEntities) {
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, StressDestroyInReverseOrder) {
    constexpr std::size_t ENTITY_COUNT = 50000;
    std::vector<entity::EntityID> entities;
    entities.reserve(ENTITY_COUNT);
    for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
        entities.emplace_back(world->createEntity());
    }
    for (auto& entitie : std::views::reverse(entities)) {
        ASSERT_TRUE(world->destroyEntity(entitie));
    }
    for (const auto& entityID : entities) {
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, StressDestroyInRandomOrder) {
    constexpr std::size_t ENTITY_COUNT = 50000;
    std::mt19937_64 randomEngine(42);
    std::vector<entity::EntityID> entities;
    entities.reserve(ENTITY_COUNT);
    for (std::size_t i = 0; i < ENTITY_COUNT; ++i) {
        entities.emplace_back(world->createEntity());
    }
    std::ranges::shuffle(entities,randomEngine);
    for (const auto& entityID : entities) {
        ASSERT_TRUE(world->destroyEntity(entityID));
    }
    for (const auto& entityID : entities) {
        EXPECT_FALSE(world->hasEntity(entityID));
    }
}

TEST_F(ECSWorldTests, StressMultipleCreateDestroyBatches) {
    constexpr std::size_t BATCH_COUNT = 100;
    constexpr std::size_t BATCH_SIZE = 1000;
    for (std::size_t batch = 0; batch < BATCH_COUNT; ++batch) {
        std::vector<entity::EntityID> entities;
        entities.reserve(BATCH_SIZE);
        for (std::size_t i = 0; i < BATCH_SIZE; ++i) {
            entities.emplace_back(world->createEntity());
        }
        for (const auto& entityID : entities) {
            ASSERT_TRUE(world->hasEntity(entityID));
        }
        for (const auto& entityID : entities) {
            ASSERT_TRUE(world->destroyEntity(entityID));
        }
        for (const auto& entityID : entities) {
            EXPECT_FALSE(world->hasEntity(entityID));
        }
    }
}

TEST_F(ECSWorldTests, RecycledHandlesNeverRegainAccess) {
    std::vector<entity::EntityID> previous;
    for (int generation = 0; generation < 128; ++generation) {
        SCOPED_TRACE(generation);
        const auto current = world->createEntity();
        for (const auto old : previous) {
            ASSERT_FALSE(world->hasEntity(old));
            ASSERT_FALSE(world->destroyEntity(old));
        }
        ASSERT_TRUE(world->hasEntity(current));
        ASSERT_TRUE(world->destroyEntity(current));
        previous.push_back(current);
    }
}
