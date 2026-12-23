#include <gtest/gtest.h>
#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>
#include "CommonCore/Binary/BInaryOperations.h"
#include "CommonCore/ECS/ECSWorld.h"
#include "CommonCore/ECS/ECSSerialization.h"

namespace cgems::ecs::serialization_tests {
    struct Score {
        std::uint32_t value{};
        bool failWrite{};
    };

    struct Team {
        std::uint8_t value{};
    };
}

namespace cgems::ecs::registry {
    template<>
    struct ComponentTraits<serialization_tests::Score> {
        static constexpr ComponentGUID ID = 0x1122334455667788ULL;
        static constexpr ComponentVersion VERSION = 2;
        static constexpr ComponentFlags FLAGS = ComponentFlags::Saveable;
    };

    template<>
    struct ComponentTraits<serialization_tests::Team> {
        static constexpr ComponentGUID ID = 0xFFEEDDCC55667788ULL;
        static constexpr ComponentVersion VERSION = 1;
        static constexpr ComponentFlags FLAGS = ComponentFlags::Saveable;
    };

    template<>
    struct ComponentSerializer<serialization_tests::Score> {
        static void serialize(const serialization_tests::Score& score, binary::BinaryWriter& writer) {
            writer.writeUInt32(score.value);
            if (score.failWrite) throw exc::CGemsException("Injected write failure");
        }

        static void deserialize(serialization_tests::Score& score, binary::BinaryReader& reader, ComponentVersion version) {
            if (version == 1) {
                score.value = reader.readUInt8() * 10;
                return;
            }
            if (version != 2) throw exc::CGemsException("Unsupported score version");
            score.value = reader.readUInt32();
            if (score.value == 999) throw exc::CGemsException("Injected read failure");
        }
    };

    template<>
    struct ComponentSerializer<serialization_tests::Team> {
        static void serialize(const serialization_tests::Team& team, binary::BinaryWriter& writer) {
            writer.writeUInt8(team.value);
        }

        static void deserialize(serialization_tests::Team& team, binary::BinaryReader& reader, ComponentVersion version) {
            if (version != 1) throw exc::CGemsException("Unsupported team version");
            team.value = reader.readUInt8();
        }
    };
}

namespace cgems::ecs::serialization_tests {
    using Serializer = registry::CGemsECSWorldSerializer;
    using Strategy = registry::ExceptionStrategy;
    using World = world::CGemsECSWorld;
    using Factory = world::CGemsECSWorldsFactory;
    using Reader = binary::BinaryReader;
    using Writer = binary::BinaryWriter;

    class ECSSerializationTest : public testing::Test {
    protected:
        std::unique_ptr<World> source = Factory::createWorld();
        std::unique_ptr<World> target = Factory::createWorld();
        Writer writer;

        void SetUp() override {
            source->registerComponent<Score>();
            source->registerComponent<Team>();
            target->registerComponent<Team>();
            target->registerComponent<Score>();
        }

        void add(std::uint32_t value, bool fail = false) {
            const auto id = source->createEntity();
            source->addComponent<Score>(id) = {value, fail};
        }

        static std::size_t count(World& world) {
            std::size_t total = 0;
            world.query<>().forEach([&](auto&) { ++total; });
            return total;
        }

        static std::vector<std::uint32_t> scores(World& world) {
            std::vector<std::uint32_t> result;
            world.query<query::Read<Score>>().forEach([&](auto& ctx) {
                result.push_back(ctx.template read<Score>().value);
            });
            std::ranges::sort(result);
            return result;
        }

        static void signature(Writer& out, registry::ComponentGUID guid = registry::ComponentTraits<Score>::ID, std::uint32_t version = 2) {
            out.writeUInt32(1);
            out.writeUInt64(guid);
            out.writeUInt32(version);
            out.writeUInt32(1);
        }

        static void row(Writer& out, std::uint32_t score) {
            out.writeUInt32(8);
            out.writeUInt32(4);
            out.writeUInt32(score);
        }
    };

    TEST_F(ECSSerializationTest, PublicWorldSaveWritesData) {
        add(42);
        source->serialize(writer, registry::ExceptionStrategy::Throw);
        ASSERT_GT(writer.getDataSize(), 0u);
        Reader reader(writer.getData());
        Serializer::deserialize(*target, reader);
        EXPECT_TRUE(reader.isFinished());
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{42}));
    }

    TEST_F(ECSSerializationTest, PublicWorldLoadConsumesData) {
        add(42);
        Serializer::serialize(*source, writer);
        Reader reader(writer.getData());
        target->deserialize(reader, registry::ExceptionStrategy::Throw);
        EXPECT_TRUE(reader.isFinished());
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{42}));
    }

    TEST_F(ECSSerializationTest, EmptyWorldAndEmptyEntityAreDistinct) {
        Serializer::serialize(*source, writer);
        ASSERT_EQ(writer.getDataSize(), 4u);
        const auto id = source->createEntity();
        Serializer::serialize(*source, writer);
        Reader reader(writer.getData());
        Serializer::deserialize(*target, reader);
        EXPECT_EQ(count(*target), 0u);
        Serializer::deserialize(*target, reader);
        EXPECT_EQ(count(*target), 1u);
        EXPECT_TRUE(reader.isFinished());
        EXPECT_TRUE(source->hasEntity(id));
    }

    TEST_F(ECSSerializationTest, SingleScoreHasExactLittleEndianLayout) {
        add(0x12345678);
        Serializer::serialize(*source, writer);
        const std::uint8_t expected[] = {
            1,0,0,0, 1,0,0,0, 0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,
            2,0,0,0, 1,0,0,0, 8,0,0,0, 4,0,0,0, 0x78,0x56,0x34,0x12
        };
        ASSERT_EQ(writer.getDataSize(), sizeof(expected));
        EXPECT_TRUE(std::ranges::equal(writer.getData(), std::as_bytes(std::span{expected})));
    }

    TEST_F(ECSSerializationTest, SameLowGuidBitsAndReverseRegistrationPreservePairs) {
        add(5);
        for (std::uint8_t team : {1, 2, 3}) {
            const auto id = source->createEntity();
            source->addComponent<Score>(id).value = team * 10;
            source->addComponent<Team>(id).value = team;
        }
        writer.writeUInt8(17);
        Serializer::serialize(*source, writer);
        writer.writeUInt8(91);
        Reader reader(writer.getData());
        ASSERT_EQ(reader.readUInt8(), 17);
        Serializer::deserialize(*target, reader);
        EXPECT_EQ(reader.readUInt8(), 91);
        EXPECT_TRUE(reader.isFinished());
        EXPECT_EQ(count(*target), 4u);
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{5, 10, 20, 30}));
        std::vector<int> pairs;
        target->query<query::Read<Score>, query::Read<Team>>().forEach([&](auto& ctx) {
            pairs.push_back(ctx.template read<Score>().value * 10 + ctx.template read<Team>().value);
        });
        std::ranges::sort(pairs);
        EXPECT_EQ(pairs, (std::vector<int>{101, 202, 303}));
    }

    TEST_F(ECSSerializationTest, OldVersionIsPassedToComponent) {
        writer.writeUInt32(1);
        signature(writer, registry::ComponentTraits<Score>::ID, 1);
        writer.writeUInt32(5);
        writer.writeUInt32(1);
        writer.writeUInt8(7);
        Reader reader(writer.getData());
        Serializer::deserialize(*target, reader);
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{70}));
        EXPECT_TRUE(reader.isFinished());
    }

    TEST_F(ECSSerializationTest, FailedWriteRestoresExistingBytes) {
        add(10);
        add(20, true);
        writer.writeUInt64(0xDEADBEEF12345678ULL);
        const auto prefix = writer.getData();
        EXPECT_THROW(Serializer::serialize(*source, writer), exc::CGemsException);
        EXPECT_EQ(writer.getData(), prefix);
        EXPECT_EQ(count(*source), 2u);
    }

    TEST_F(ECSSerializationTest, SkippedWriteLeavesNoSizePlaceholder) {
        add(10);
        add(20, true);
        add(30);
        Serializer::serialize(*source, writer, Strategy::Skip);
        Reader reader(writer.getData());
        Serializer::deserialize(*target, reader);
        EXPECT_TRUE(reader.isFinished());
        EXPECT_EQ(count(*target), 2u);
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{10, 30}));
    }

    TEST_F(ECSSerializationTest, FailedFirstComponentSkipsRemainingComponentsOnlyForThatRow) {
        for (const int value : {11, 999, 33}) {
            const auto id = source->createEntity();
            source->addComponent<Score>(id).value = value;
            source->addComponent<Team>(id).value = 8;
        }
        Serializer::serialize(*source, writer);
        for (const auto strategy : {Strategy::Skip, Strategy::WarnAndSkip}) {
            auto result = Factory::createWorld();
            result->registerComponent<Score>();
            result->registerComponent<Team>();
            Reader reader(writer.getData());
            Serializer::deserialize(*result, reader, strategy);
            EXPECT_EQ(count(*result), 2u);
            EXPECT_EQ(scores(*result), (std::vector<std::uint32_t>{11, 33}));
            EXPECT_TRUE(reader.isFinished());
        }
    }

    TEST_F(ECSSerializationTest, ThrowRemovesPartialEntityAndRestoresNonzeroPosition) {
        const auto before = target->createEntity();
        target->addComponent<Score>(before).value = 21;
        add(999);
        writer.writeUInt8(6);
        Serializer::serialize(*source, writer);
        Reader reader(writer.getData());
        reader.skip(1);
        EXPECT_THROW(Serializer::deserialize(*target, reader), exc::CGemsException);
        EXPECT_EQ(reader.getPosition(), 1u);
        EXPECT_EQ(count(*target), 1u);
        EXPECT_TRUE(target->hasEntity(before));
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{21}));
    }

    TEST_F(ECSSerializationTest, UnknownGuidSkipsEntireSignatureAndAllItsRows) {
        writer.writeUInt32(2);
        writer.writeUInt32(2);
        writer.writeUInt64(10000000000ULL);
        writer.writeUInt32(1);
        writer.writeUInt64(registry::ComponentTraits<Score>::ID);
        writer.writeUInt32(2);
        writer.writeUInt32(2);
        for (int i = 0; i < 2; ++i) {
            writer.writeUInt32(12);
            writer.writeUInt32(0);
            writer.writeUInt32(4);
            writer.writeUInt32(i);
        }
        signature(writer);
        row(writer, 73);
        Reader reader(writer.getData());
        EXPECT_THROW(Serializer::deserialize(*target, reader), exc::CGemsException);
        ASSERT_EQ(reader.getPosition(), 0u);
        Serializer::deserialize(*target, reader, Strategy::Skip);
        EXPECT_TRUE(reader.isFinished());
        EXPECT_EQ(scores(*target), (std::vector<std::uint32_t>{73}));
        EXPECT_EQ(count(*target), 1u);
    }

    TEST_F(ECSSerializationTest, EveryTruncatedPrefixFailsWithoutCreatingAnEntity) {
        add(32);
        Serializer::serialize(*source, writer);
        ASSERT_GT(writer.getDataSize(), 0u);
        for (std::size_t end = 0; end < writer.getDataSize(); ++end) {
            SCOPED_TRACE(end);
            Reader reader(std::span<const std::byte>(writer.getData()).first(end));
            EXPECT_THROW(Serializer::deserialize(*target, reader), exc::CGemsException);
            EXPECT_EQ(reader.getPosition(), 0u);
            ASSERT_EQ(count(*target), 0u);
        }
    }

    TEST_F(ECSSerializationTest, InvalidComponentLengthsCannotConsumeNextRow) {
        for (const std::uint32_t size : {3u, 4u, 5u, 100u}) {
            SCOPED_TRACE(size);
            Writer out;
            out.writeUInt32(1);
            out.writeUInt32(1);
            out.writeUInt64(registry::ComponentTraits<Score>::ID);
            out.writeUInt32(2);
            out.writeUInt32(2);
            out.writeUInt32(9);
            out.writeUInt32(size);
            out.writeUInt32(777);
            out.writeUInt8(0);
            row(out, 42);
            Reader reader(out.getData());
            auto result = Factory::createWorld();
            result->registerComponent<Score>();
            Serializer::deserialize(*result, reader, Strategy::Skip);
            EXPECT_TRUE(reader.isFinished());
            EXPECT_EQ(count(*result), 1u);
            EXPECT_EQ(scores(*result), (std::vector<std::uint32_t>{42}));
        }
    }

    TEST_F(ECSSerializationTest, TruncatedSignatureCannotBeSkipped) {
        writer.writeUInt32(1);
        writer.writeUInt32(10000);
        Reader reader(writer.getData());
        EXPECT_THROW(Serializer::deserialize(*target, reader, Strategy::Skip), exc::CGemsException);
        EXPECT_EQ(reader.getPosition(), 0u);
        EXPECT_EQ(count(*target), 0u);
    }
}
