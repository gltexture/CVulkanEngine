//
// Created by gltex on 19.12.2026.
//

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <tuple>
#include <utility>

#include "CommonCore/ECS/ECSRegistry.h"

namespace cgems::ecs::registry::stress {
    template<std::size_t Index>
    struct StressComponent {
        std::uint64_t value{};
    };

    template<typename Sequence>
    struct StressComponents;

    template<std::size_t... Indices>
    struct StressComponents<std::index_sequence<Indices...>> {
        using Types = std::tuple<StressComponent<Indices>...>;
    };

    template<std::size_t Count>
    using GenerateStressComponents = typename StressComponents<std::make_index_sequence<Count>>::Types;
}

namespace cgems::ecs::registry {
    template<std::size_t Index>
    struct ComponentTraits<stress::StressComponent<Index>> {
        static constexpr ComponentGUID ID = 100000 + Index;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr auto FLAGS = ComponentFlags{};
    };
}

namespace cgems::ecs::registry::tests {
    struct CollisionComponent {
        std::uint32_t value{};
    };

    struct Position {
        float x{};
        float y{};
    };

    struct Velocity {
        float x{};
        float y{};
    };

    struct Health {
        int value{};
    };

    struct Name {
        std::string value;
    };

    struct UnknownComponent {
        int value{};
    };

}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<tests::CollisionComponent> {
        static constexpr ComponentGUID ID = 1001;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr auto FLAGS = ComponentFlags{};
    };

    template<>
    struct ComponentTraits<tests::Position> {
        static constexpr ComponentGUID ID = 1001;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr auto FLAGS = ComponentFlags{};
    };

    template<>
    struct ComponentTraits<tests::Velocity> {
        static constexpr ComponentGUID ID = 1002;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr auto FLAGS = ComponentFlags{};
    };

    template<>
    struct ComponentTraits<tests::Health> {
        static constexpr ComponentGUID ID = 1003;
        static constexpr ComponentVersion VERSION = 2;
        static constexpr auto FLAGS = ComponentFlags{};
    };

    template<>
    struct ComponentTraits<tests::Name> {
        static constexpr ComponentGUID ID = 1004;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr auto FLAGS = ComponentFlags{};
    };

    template<>
    struct ComponentTraits<tests::UnknownComponent> {
        static constexpr ComponentGUID ID = 1005;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr auto FLAGS = ComponentFlags{};
    };

    class ECSRegistryTests : public testing::Test {
    protected:
        CGemsECSComponentsRegistry registry {};
    };
}

using namespace cgems::ecs::registry;
using namespace cgems::ecs::registry::tests;
using namespace cgems::ecs::registry::stress;

TEST_F(ECSRegistryTests, RegisterComponent) {
    const auto id = registry.registerComponent<Position>();
    EXPECT_EQ(id, 0);
    EXPECT_EQ(registry.getTypeID<Position>(), id);
}

TEST_F(ECSRegistryTests, RegisterMultipleComponents) {
    const auto positionID = registry.registerComponent<Position>();
    const auto velocityID = registry.registerComponent<Velocity>();
    const auto healthID = registry.registerComponent<Health>();
    EXPECT_NE(positionID, velocityID);
    EXPECT_NE(positionID, healthID);
    EXPECT_NE(velocityID, healthID);
}

TEST_F(ECSRegistryTests, RegisterSameComponentMultipleTimes) {
    const auto firstID = registry.registerComponent<Position>();
    const auto secondID = registry.registerComponent<Position>();
    const auto thirdID = registry.registerComponent<Position>();
    EXPECT_EQ(firstID, secondID);
    EXPECT_EQ(secondID, thirdID);
}

TEST_F(ECSRegistryTests, RegisterComponentsInDifferentOrder) {
    const auto velocityID = registry.registerComponent<Velocity>();
    const auto positionID = registry.registerComponent<Position>();
    EXPECT_NE(positionID, velocityID);
    EXPECT_EQ(registry.getTypeID<Position>(), positionID);
    EXPECT_EQ(registry.getTypeID<Velocity>(), velocityID);
}

TEST_F(ECSRegistryTests, GetTypeIDByType) {
    const auto expectedID = registry.registerComponent<Position>();
    const auto actualID = registry.getTypeID<Position>();
    ASSERT_TRUE(actualID.has_value());
    EXPECT_EQ(*actualID, expectedID);
}

TEST_F(ECSRegistryTests, GetTypeIDByGUID) {
    const auto expectedID = registry.registerComponent<Position>();
    const auto actualID = registry.getTypeID(ComponentTraits<Position>::ID);
    ASSERT_TRUE(actualID.has_value());
    EXPECT_EQ(*actualID, expectedID);
}

TEST_F(ECSRegistryTests, GetTypeIDForUnregisteredTypeReturnsNullopt) {
    EXPECT_FALSE(registry.getTypeID<UnknownComponent>().has_value());
}

TEST_F(ECSRegistryTests, GetTypeIDForUnknownGUIDReturnsNullopt) {
    EXPECT_FALSE(registry.getTypeID(999999).has_value());
}

TEST_F(ECSRegistryTests, GetMetaByID) {
    const auto id = registry.registerComponent<Position>();
    const auto* meta = registry.getMetaByID(id);
    ASSERT_NE(meta, nullptr);
    EXPECT_EQ(meta->_typeID, id);
    EXPECT_EQ(meta->_guid, ComponentTraits<Position>::ID);
    EXPECT_EQ(meta->_version, ComponentTraits<Position>::VERSION);
    EXPECT_EQ(meta->_componentFlags, ComponentTraits<Position>::FLAGS);
}

TEST_F(ECSRegistryTests, GetMetaByGUID) {
    const auto id = registry.registerComponent<Position>();
    const auto* meta = registry.getMetaByGUID(ComponentTraits<Position>::ID);
    ASSERT_NE(meta, nullptr);
    EXPECT_EQ(meta->_typeID, id);
}

TEST_F(ECSRegistryTests, GetMetaByUnknownIDReturnsNullptr) {
    EXPECT_EQ(registry.getMetaByID(999999), nullptr);
}

TEST_F(ECSRegistryTests, GetMetaByUnknownGUIDReturnsNullptr) {
    EXPECT_EQ(registry.getMetaByGUID(999999), nullptr);
}

TEST_F(ECSRegistryTests, GetMetaByIDAndGUIDReturnsSameMeta) {
    const auto id = registry.registerComponent<Position>();
    EXPECT_EQ(registry.getMetaByID(id), registry.getMetaByGUID(ComponentTraits<Position>::ID));
}

TEST_F(ECSRegistryTests, Register500Components) {
    constexpr std::size_t COMPONENT_COUNT = 500;
    const auto registerAll = [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
        return std::array<ComponentTypeID, COMPONENT_COUNT>{
            registry.registerComponent<StressComponent<Indices>>()...
        };
    };
    const auto ids = registerAll(std::make_index_sequence<COMPONENT_COUNT>{});
    for (std::size_t i = 0; i < COMPONENT_COUNT; ++i) {
        EXPECT_EQ(ids[i], i);
    }
}

TEST_F(ECSRegistryTests, RepeatedRegistrationPreservesIDs) {
    constexpr std::size_t COMPONENT_COUNT = 200;
    const auto registerAll = [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
        return std::array<ComponentTypeID, COMPONENT_COUNT>{
            registry.registerComponent<StressComponent<Indices>>()...
        };
    };
    const auto firstIDs = registerAll(std::make_index_sequence<COMPONENT_COUNT>{});
    for (int iteration = 0; iteration < 100; ++iteration) {
        const auto currentIDs = registerAll(
            std::make_index_sequence<COMPONENT_COUNT>{}
        );
        EXPECT_EQ(currentIDs, firstIDs);
    }
}

TEST_F(ECSRegistryTests, FindAllRegisteredComponents) {
    constexpr std::size_t COMPONENT_COUNT = 300;
    const auto registerAndCheck = [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
        (
            [&] {
                using Component = StressComponent<Indices>;
                const auto id = registry.registerComponent<Component>();
                const auto typeID = registry.getTypeID<Component>();
                const auto guidID = registry.getTypeID(ComponentTraits<Component>::ID);
                ASSERT_TRUE(typeID.has_value());
                ASSERT_TRUE(guidID.has_value());
                EXPECT_EQ(*typeID, id);
                EXPECT_EQ(*guidID, id);
            }(), ...
        );
    };
    registerAndCheck(std::make_index_sequence<COMPONENT_COUNT>{});
}

TEST_F(ECSRegistryTests, MetaPointersRemainStableAfterRegistration) {
    constexpr std::size_t COMPONENT_COUNT = 300;
    constexpr std::size_t ADDITIONAL_COUNT = 100;
    std::array<const ComponentMeta*, COMPONENT_COUNT> metas{};
    const auto registerAndSave = [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
        (
            [&] {
                using Component = StressComponent<Indices>;
                const auto id = registry.registerComponent<Component>();
                metas[Indices] = registry.getMetaByID(id);
                ASSERT_NE(metas[Indices], nullptr);
            }(), ...
        );
    };
    const auto registerAdditional = [&]<std::size_t... Indices>(std::index_sequence<Indices...>) {
        (
            registry.registerComponent<StressComponent<COMPONENT_COUNT + Indices>>(), ...
        );
    };
    registerAndSave(std::make_index_sequence<COMPONENT_COUNT>{});
    registerAdditional(std::make_index_sequence<ADDITIONAL_COUNT>{});
    for (std::size_t i = 0; i < COMPONENT_COUNT; ++i) {
        ASSERT_NE(metas[i], nullptr);
        EXPECT_EQ(registry.getMetaByID(static_cast<ComponentTypeID>(i)), metas[i]);
    }
}

TEST_F(ECSRegistryTests, RegisterComponentWithDuplicateGUIDThrows) {
    registry.registerComponent<Position>();
    EXPECT_THROW(registry.registerComponent<CollisionComponent>(), std::exception);
    EXPECT_FALSE(registry.getTypeID<CollisionComponent>().has_value());
    const auto original = registry.getTypeID<Position>();
    ASSERT_TRUE(original.has_value());
    EXPECT_EQ(registry.getTypeID(ComponentTraits<Position>::ID), original);
    EXPECT_EQ(registry.getMetaByGUID(ComponentTraits<Position>::ID), registry.getMetaByID(*original));
    EXPECT_EQ(registry.registerComponent<Position>(), *original);
    EXPECT_NE(registry.registerComponent<Velocity>(), *original);
}

TEST_F(ECSRegistryTests, RegisteredComponentMetadataIsCorrect) {
    const auto typeID = registry.registerComponent<Position>();
    const auto* meta = registry.getMetaByID(typeID);
    ASSERT_NE(meta, nullptr);
    EXPECT_EQ(meta->_typeID, typeID);
    EXPECT_EQ(meta->_guid, ComponentTraits<Position>::ID);
    EXPECT_EQ(meta->_version, ComponentTraits<Position>::VERSION);
    EXPECT_EQ(meta->_componentFlags, ComponentTraits<Position>::FLAGS);
}

TEST_F(ECSRegistryTests, RegisterComponentRollsBackAfterMetaCreationFailure) {
    registry._failurePoint = failure_point::AFTER_REGISTER_TYPE;
    EXPECT_THROW(registry.registerComponent<Position>(),std::exception);
    EXPECT_FALSE(registry.getTypeID<Position>().has_value());
    EXPECT_FALSE(registry.getTypeID(ComponentTraits<Position>::ID).has_value());
    EXPECT_EQ(registry.getMetaByGUID(ComponentTraits<Position>::ID), nullptr);
    EXPECT_EQ(registry.getMetaByID(0), nullptr);
    const auto id = registry.registerComponent<Position>();
    EXPECT_EQ(id, 0);
    EXPECT_TRUE(registry.getTypeID<Position>().has_value());
}

TEST_F(ECSRegistryTests, RegisterComponentRollsBackAfterTypeIDInsertionFailure) {
    registry._failurePoint = failure_point::AFTER_REG_ID;
    EXPECT_THROW(registry.registerComponent<Position>(),std::exception);
    EXPECT_FALSE(registry.getTypeID<Position>().has_value());
    EXPECT_FALSE(registry.getTypeID(ComponentTraits<Position>::ID).has_value());
    EXPECT_EQ(registry.getMetaByGUID(ComponentTraits<Position>::ID), nullptr);
    EXPECT_EQ(registry.getMetaByID(0), nullptr);
    const auto id = registry.registerComponent<tests::Position>();
    EXPECT_EQ(id, 0);
    EXPECT_TRUE(registry.getTypeID<Position>().has_value());
}

TEST_F(ECSRegistryTests, RegisterComponentRollsBackAfterMetaInsertionFailure) {
    registry._failurePoint = failure_point::AFTER_META_INSERT;
    EXPECT_THROW(registry.registerComponent<Position>(), std::exception);
    EXPECT_EQ(registry.getMetaByID(0), nullptr);
    EXPECT_EQ(registry.getMetaByGUID(ComponentTraits<Position>::ID), nullptr);
    EXPECT_FALSE(registry.getTypeID<Position>().has_value());
    const auto id = registry.registerComponent<Position>();
    EXPECT_EQ(id, 0);
}
