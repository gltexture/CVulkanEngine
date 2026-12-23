//
// Created by ded on 10.12.2026.
//

#pragma once

#include "ECSArchetypes.h"
#include "ECSRegistry.h"
#include "CommonCore/Utility/System.h"

namespace cgems::binary {
    class BinaryReader;
    class BinaryWriter;
}

namespace cgems::ecs::world {
    class CGemsECSWorld;
}

namespace cgems::ecs::registry {
    template<typename T>
    struct ComponentSerializer;

    enum class ExceptionStrategy : std::uint8_t {
        Throw,
        WarnAndSkip,
        Skip
    };

    class CGemsECSWorldSerializer {
    public:
        CGemsECSWorldSerializer() = default;
        ~CGemsECSWorldSerializer() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsECSWorldSerializer);

        static void serialize(const world::CGemsECSWorld& world, binary::BinaryWriter& writer, ExceptionStrategy exceptionStrategy = ExceptionStrategy::Throw);
        static void deserialize(world::CGemsECSWorld& world, binary::BinaryReader& reader, ExceptionStrategy exceptionStrategy = ExceptionStrategy::Throw);

    private:
        struct DeserializedComponentMeta {
            ComponentTypeID _typeID;
            ComponentVersion _version;
            const ComponentMeta* _meta;
        };
        using DeserializedData = std::optional<std::vector<DeserializedComponentMeta>>;

        static bool serializeArchetypeSignature(const world::CGemsECSWorld& world,
                                                std::vector<const ComponentMeta*>& metaPerSignatureID,
                                                const archetype::ArchetypeSignature& archetypeSignature,
                                                binary::BinaryWriter& writer, ExceptionStrategy exceptionStrategy = ExceptionStrategy::Throw);

        static DeserializedData deserializeArchetypeSignature(const world::CGemsECSWorld& world, binary::BinaryReader& reader, ExceptionStrategy exceptionStrategy);
    };
}
