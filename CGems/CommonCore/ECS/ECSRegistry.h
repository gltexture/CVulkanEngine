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

#include "ECSComponent.h"
#include "ECSTestFailurePoints.h"
#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/System.h"

namespace cgems::ecs::storage {
    class IComponentStorage;
}

namespace cgems::ecs::registry {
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

#ifdef CGEMS_BUILD_TESTS
        ECSAutoTestFailurePoint _failurePoint{0};
#endif

        void checkFailurePoint(const ECSAutoTestFailurePoint point) {
#ifdef CGEMS_BUILD_TESTS
            if (this->_failurePoint == point) {
                this->_failurePoint = 0;
                throw exc::CGemsException("Injected ECS failure");
            }
#endif
        }

    private:
#ifdef CGEMS_BUILD_TESTS
        friend class ECSRegistryTests;
#endif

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