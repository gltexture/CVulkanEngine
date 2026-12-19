//
// Created by gltex on 19.12.2026.
//


#include <random>
#include <gtest/gtest.h>

#include <ranges>
#include <vector>
#include "CommonCore/ECS/ECSworld.h"

using namespace cgems::ecs;

namespace {
    class ECSWorldExceptionTests : public testing::Test {
    protected:
        std::unique_ptr<world::CGemsECSWorld> world = world::CGemsECSWorldsFactory::createWorld();
    };
}

TEST_F(ECSWorldExceptionTests, DestroyInvalidEntityReturnsFalse) {
    constexpr entity::EntityID invalidEntity{};
    EXPECT_NO_THROW({
        EXPECT_FALSE(world->destroyEntity(invalidEntity));
    });
}

TEST_F(ECSWorldExceptionTests, DestroyEntityFromAnotherWorldReturnsFalse) {
    const auto otherWorld = world::CGemsECSWorldsFactory::createWorld();
    ASSERT_NE(otherWorld, nullptr);
    const auto entityID = otherWorld->createEntity();
    EXPECT_FALSE(world->destroyEntity(entityID));
    EXPECT_TRUE(otherWorld->hasEntity(entityID));
}

TEST_F(ECSWorldExceptionTests, InvalidDestroyDoesNotCorruptWorld) {
    const auto firstEntity = world->createEntity();
    const auto secondEntity = world->createEntity();
    constexpr entity::EntityID invalidEntity{};
    EXPECT_FALSE(world->destroyEntity(invalidEntity));
    EXPECT_TRUE(world->hasEntity(firstEntity));
    EXPECT_TRUE(world->hasEntity(secondEntity));
    const auto thirdEntity = world->createEntity();
    EXPECT_TRUE(world->hasEntity(thirdEntity));
}

TEST_F(ECSWorldExceptionTests, DestroyStaleEntityDoesNotAffectNewEntity) {
    const auto oldEntity = world->createEntity();
    ASSERT_TRUE(world->destroyEntity(oldEntity));
    const auto newEntity = world->createEntity();
    EXPECT_FALSE(world->destroyEntity(oldEntity));
    EXPECT_TRUE(world->hasEntity(newEntity));
}

TEST_F(ECSWorldExceptionTests, WorldRemainsUsableAfterInvalidOperations) {
    for (std::size_t i = 0; i < 100; ++i) {
        constexpr entity::EntityID invalidEntity{};
        EXPECT_FALSE(world->destroyEntity(invalidEntity));
    }
    const auto entityID = world->createEntity();
    EXPECT_TRUE(world->hasEntity(entityID));
    EXPECT_TRUE(world->destroyEntity(entityID));
}