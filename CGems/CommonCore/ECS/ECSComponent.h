//
// Created by gltex on 18.12.2026.
//

#pragma once

#include <concepts>
#include <cstdint>
#include <type_traits>

#include "ECSComponentFlags.h"

namespace cgems::binary {
    class BinaryReader;
    class BinaryWriter;
}

namespace cgems::ecs::registry {
    using ComponentGUID = uint64_t;
    using ComponentTypeID = uint32_t;
    using ComponentVersion = uint32_t;

    template<typename T>
    struct ComponentTraits;

    template<typename T>
    struct ComponentSerializer;

    template<typename T>
    concept ECSComponentBasicRequirements =
        std::is_default_constructible_v<T> &&
            std::is_object_v<T> &&
                !std::is_const_v<T> &&
                    !std::is_volatile_v<T> &&
                        std::is_nothrow_move_assignable_v<T> &&
                            std::is_nothrow_move_constructible_v<T> &&
                                std::is_nothrow_destructible_v<T>;

    template<typename... Types>
    struct CGemsECSUniqueObjects;

    template<typename T>
    struct CGemsECSUniqueObjects<T> : std::true_type {};

    template<typename First, typename... Rest>
    struct CGemsECSUniqueObjects<First, Rest...> : std::bool_constant<
        (!std::is_same_v<First, Rest> && ...) && CGemsECSUniqueObjects<Rest...>::value
    > {};

    template<>
    struct CGemsECSUniqueObjects<> : std::true_type {};

    template<typename T>
    concept CGemsECSComponent = requires {
        { ComponentTraits<T>::ID } -> std::convertible_to<ComponentGUID>;
        { ComponentTraits<T>::VERSION } -> std::convertible_to<ComponentVersion>;
        { ComponentTraits<T>::FLAGS } -> std::convertible_to<ComponentFlags>;
    } && ECSComponentBasicRequirements<T>;

    template<typename T>
    concept ECSComponentSerializable = requires(const T& component, T& mutableComponent, binary::BinaryWriter& writer, binary::BinaryReader& reader, ComponentVersion componentVersion) {
        { ComponentSerializer<T>::serialize(component, writer) } -> std::same_as<void>;
        { ComponentSerializer<T>::deserialize(mutableComponent, reader, componentVersion) } -> std::same_as<void>;
    };
}
