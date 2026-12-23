//
// Created by gltex on 20.12.2026.
//

#include "CommonCore/ECS/ECSArchetypes.h"

#include "gtest/gtest.h"

namespace cgems::ecs::archetype {
    TEST(ECSArchetypeExceptionTests, AddEntityRollsBackAfterEntityInsertFailure) {
        CGemsECSArchetype archetype({});
        EXPECT_EQ(archetype.addEntity(10), 0);
        EXPECT_EQ(archetype.addEntity(20), 1);
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 20);
        archetype._failurePoint = failure_point::BEFORE_ENTITY_INSERT;
        EXPECT_THROW(archetype.addEntity(30), std::runtime_error);
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 20);
        EXPECT_EQ(archetype.addEntity(40), 2);
        ASSERT_EQ(archetype.getEntityCount(), 3);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 20);
        EXPECT_EQ(archetype.getEntity(2), 40);
        const auto movedEntity = archetype.removeEntity(1);
        ASSERT_TRUE(movedEntity.has_value());
        EXPECT_EQ(movedEntity->first, 40);
        EXPECT_EQ(movedEntity->second, 1);
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 40);
        archetype._failurePoint = failure_point::BEFORE_ENTITY_INSERT;
        EXPECT_THROW(archetype.addEntity(50), std::runtime_error);
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 40);
        EXPECT_EQ(archetype.addEntity(60), 2);
        ASSERT_EQ(archetype.getEntityCount(), 3);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 40);
        EXPECT_EQ(archetype.getEntity(2), 60);
        EXPECT_FALSE(archetype.removeEntity(2).has_value());
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 40);
        EXPECT_TRUE(archetype.removeEntity(0).has_value());
        EXPECT_FALSE(archetype.removeEntity(0).has_value());
        EXPECT_TRUE(archetype.isEmpty());
        EXPECT_EQ(archetype.getEntityCount(), 0);
        EXPECT_EQ(archetype.addEntity(70), 0);
        ASSERT_EQ(archetype.getEntityCount(), 1);
        EXPECT_EQ(archetype.getEntity(0), 70);
    }

    TEST(ECSArchetypeTests, AddEntitiesMaintainsConsistency) {
        CGemsECSArchetype archetype({});
        const entity::EntityIndex entity1 = 10;
        const entity::EntityIndex entity2 = 20;
        const entity::EntityIndex entity3 = 30;
        const auto index1 = archetype.addEntity(entity1);
        const auto index2 = archetype.addEntity(entity2);
        const auto index3 = archetype.addEntity(entity3);
        ASSERT_EQ(archetype.getEntityCount(), 3);
        EXPECT_EQ(index1, 0);
        EXPECT_EQ(index2, 1);
        EXPECT_EQ(index3, 2);
        EXPECT_EQ(archetype.getEntity(index1), entity1);
        EXPECT_EQ(archetype.getEntity(index2), entity2);
        EXPECT_EQ(archetype.getEntity(index3), entity3);
        EXPECT_FALSE(archetype.isEmpty());
    }

    TEST(ECSArchetypeTests, RemoveEntitiesMaintainsConsistency) {
        CGemsECSArchetype archetype({});
        archetype.addEntity(10);
        archetype.addEntity(20);
        archetype.addEntity(30);
        const auto movedEntity = archetype.removeEntity(1);
        ASSERT_TRUE(movedEntity.has_value());
        EXPECT_EQ(movedEntity->first, 30);
        EXPECT_EQ(movedEntity->second, 1);
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 10);
        EXPECT_EQ(archetype.getEntity(1), 30);
        const auto removedLastEntity = archetype.removeEntity(1);
        EXPECT_FALSE(removedLastEntity.has_value());
        ASSERT_EQ(archetype.getEntityCount(), 1);
        EXPECT_EQ(archetype.getEntity(0), 10);
        const auto removedFinalEntity = archetype.removeEntity(0);
        EXPECT_FALSE(removedFinalEntity.has_value());
        EXPECT_TRUE(archetype.isEmpty());
        EXPECT_EQ(archetype.getEntityCount(), 0);
    }

    TEST(ECSArchetypeTests, AddAndRemoveEntitiesMaintainsConsistency) {
        CGemsECSArchetype archetype({});
        archetype.addEntity(10);
        archetype.addEntity(20);
        archetype.removeEntity(0);
        ASSERT_EQ(archetype.getEntityCount(), 1);
        EXPECT_EQ(archetype.getEntity(0), 20);
        archetype.addEntity(30);
        archetype.addEntity(40);
        ASSERT_EQ(archetype.getEntityCount(), 3);
        EXPECT_EQ(archetype.getEntity(0), 20);
        EXPECT_EQ(archetype.getEntity(1), 30);
        EXPECT_EQ(archetype.getEntity(2), 40);
        archetype.removeEntity(1);
        ASSERT_EQ(archetype.getEntityCount(), 2);
        EXPECT_EQ(archetype.getEntity(0), 20);
        EXPECT_EQ(archetype.getEntity(1), 40);
    }

    TEST(ECSArchetypeExceptionTests, SwapRemovalReportsEveryMovedRow) {
        CGemsECSArchetype archetype({});
        std::vector<entity::EntityIndex> expected{31, 57, 91, 4, 33, 19, 105};
        for (const auto id : expected) {
            archetype.addEntity(id);
        }
        while (!expected.empty()) {
            const auto row = expected.size() / 2;
            const auto moved = archetype.removeEntity(row);
            ASSERT_EQ(moved.has_value(), row != expected.size() - 1);
            if (moved) {
                EXPECT_EQ(moved->first, expected.back());
                EXPECT_EQ(moved->second, row);
            }
            expected[row] = expected.back();
            expected.pop_back();
            ASSERT_EQ(archetype.getEntityCount(), expected.size());
            for (std::size_t i = 0; i < expected.size(); ++i) {
                EXPECT_EQ(archetype.getEntity(i), expected[i]);
            }
        }
    }
}
