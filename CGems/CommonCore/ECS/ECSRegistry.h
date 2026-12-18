//
// Created by ded on 10.12.2026.
//

#pragma once

#include <concepts>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <typeindex>
#include <type_traits>
#include <unordered_map>

#include "ECSComponentFlags.h"
#include "ECSSerialization.h"
#include "CommonCore/Utility/System.h"

namespace cgems::ecs::storage {
    class IComponentStorage;
}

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

    struct ComponentMeta {
        ComponentTypeID _typeID{};
        ComponentGUID _guid{};
        ComponentVersion _version{};
        ComponentFlags _componentFlags{};

        std::function<std::unique_ptr<storage::IComponentStorage>()> _createStorage;

        std::function<void(const void*, BinaryWriter&)> _serialize;
        std::function<void(void*, BinaryReader&)> _deserialize;
    };

    class CGemsComponentsRegistry {
    public:
        CGemsComponentsRegistry() = default;
        ~CGemsComponentsRegistry() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsComponentsRegistry);

        template<ECSComponent Component>
        ComponentTypeID registerComponent();

        template<ECSComponent Component>
        [[nodiscard]] std::optional<ComponentTypeID> getTypeID() const;

        [[nodiscard]] std::optional<ComponentTypeID> getTypeID(ComponentGUID guid) const;

        [[nodiscard]] const ComponentMeta* getMetaID(ComponentTypeID id) const;

        [[nodiscard]] const ComponentMeta* getMetaGUID(ComponentGUID guid) const;

    private:
        template<ECSComponent Component>
        ComponentMeta& registerComponentMeta(ComponentTypeID typeID);

        ComponentTypeID _nextTypeID{};

        std::unordered_map<std::type_index, ComponentTypeID> _typeToID;
        std::unordered_map<ComponentGUID, ComponentTypeID> _guidToID;

        std::deque<ComponentMeta> _components;
    };
}

#include "ECSRegistry.tpp"

/*
template<ECSComponent Component>
ComponentMeta createComponentMeta(ComponentTypeID typeID) {
    return ComponentMeta{
        ._typeID = typeID,
        ._guid = ComponentTraits<Component>::ID,
        ._version = ComponentTraits<Component>::VERSION,
        ._componentFlags = ComponentTraits<Component>::FLAGS,

        ._createStorage = [] {
            return std::make_unique<CGemsComponentStorage<Component>>();
        },

        ._serialize = [](const void* component, BinaryWriter& writer) {
            ComponentSerializer<Component>::serialize(
                *static_cast<const Component*>(component),
                writer
            );
        },

        ._deserialize = [](void* component, BinaryReader& reader) {
            ComponentSerializer<Component>::deserialize(
                *static_cast<Component*>(component),
                reader
            );
        }
    };
}
 */