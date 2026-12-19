//
// Created by gltex on 18.12.2026.
//

#pragma once

#include <concepts>
#include <cstdint>
#include <type_traits>

#include "ECSComponentFlags.h"
#include "ECSSerialization.h"

namespace cgems::ecs::registry {
    class BinaryWriter;
    class BinaryReader;

    using ComponentGUID = uint64_t;
    using ComponentTypeID = uint32_t;
    using ComponentVersion = uint32_t;

    template<typename T>
    struct ComponentTraits;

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
    struct ECSUniqueObjects;

    template<typename T>
    struct ECSUniqueObjects<T> : std::true_type {};

    template<typename First, typename... Rest>
    struct ECSUniqueObjects<First, Rest...> : std::bool_constant<
        (!std::is_same_v<First, Rest> && ...) && ECSUniqueObjects<Rest...>::value
    > {};

    template<>
    struct ECSUniqueObjects<> : std::true_type {};

    template<typename T>
    concept ECSComponent = requires {
        { ComponentTraits<T>::ID } -> std::convertible_to<ComponentGUID>;
        { ComponentTraits<T>::VERSION } -> std::convertible_to<ComponentVersion>;
        { ComponentTraits<T>::FLAGS } -> std::convertible_to<ComponentFlags>;
    } && ECSComponentBasicRequirements<T>;

    template<typename T>
    concept ECSComponentSerializable = requires(const T& component, T& mutableComponent, BinaryWriter& writer, BinaryReader& reader) {
        { ComponentSerializer<T>::serialize(component, writer) } -> std::same_as<void>;
        { ComponentSerializer<T>::deserialize(mutableComponent, reader) } -> std::same_as<void>;
    };
}
