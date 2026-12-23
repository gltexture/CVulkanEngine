//
// Created by ded on 10.12.2026.
//

#pragma once

#include "ECSStorage.h"
#include "ECSTestFailurePoints.h"
#include "CommonCore/Utility/Exceptions.h"

namespace cgems::ecs::registry {
    template<CGemsECSComponent Component>
    ComponentMeta& CGemsECSComponentsRegistry::registerComponentMeta(ComponentTypeID typeID) {
        constexpr ComponentFlags flags = ComponentTraits<Component>::FLAGS;
        constexpr bool needsSerialization = hasAnyFlag(flags, ComponentFlags::Saveable | ComponentFlags::Replicated);
        constexpr ComponentGUID guid = ComponentTraits<Component>::ID;

        static_assert(!(hasFlag(flags, ComponentFlags::Transient) && hasAnyFlag(flags, ComponentFlags::Saveable | ComponentFlags::Replicated)), "Transient components cannot be Saveable or Replicated");

        if constexpr (needsSerialization) {
            static_assert(ECSComponentSerializable<Component>, "Saveable or Replicated components must provide ComponentSerializer");
        }
        if (this->_guidToID.contains(guid)) {
            throw exc::CGemsException("Component GUID is already registered!");
        }
        this->_components.push_back({
            ._typeID = typeID,
            ._guid = guid,
            ._version = ComponentTraits<Component>::VERSION,
            ._componentFlags = flags,
            ._dataSize = sizeof(Component),
            ._createStorage = [] {
                return std::make_unique<storage::CGemsComponentStorage<Component>>();
            },
            ._serialize = [](const void* component, binary::BinaryWriter& writer) {
                if constexpr (needsSerialization) {
                    ComponentSerializer<Component>::serialize(*static_cast<const Component*>(component), writer);
                }
            },
            ._deserialize = [](void* component, binary::BinaryReader& reader, ComponentVersion version) {
                if constexpr (needsSerialization) {
                    ComponentSerializer<Component>::deserialize(*static_cast<Component*>(component), reader, version);
                }
            }
        });

        try {
            this->checkFailurePoint(failure_point::AFTER_META_INSERT);
            if (const auto [it, inserted] = this->_guidToID.emplace(guid, typeID); !inserted) {
                throw exc::CGemsException("Component GUID is already registered!");
            }
        } catch (...) {
            this->_components.pop_back();
            throw;
        }
        return this->_components.back();
    }

    template<CGemsECSComponent Component>
    ComponentTypeID CGemsECSComponentsRegistry::registerComponent() {
        const std::type_index typeID = typeid(Component);
        if (const auto it = this->_typeToID.find(typeID); it != this->_typeToID.end()) {
            return it->second;
        }
        const ComponentTypeID id = this->_nextTypeID;
        this->registerComponentMeta<Component>(id);
        try {
            this->checkFailurePoint(failure_point::AFTER_REGISTER_TYPE);
            if (const auto [it, inserted] = this->_typeToID.emplace(typeID, id); !inserted) {
                throw exc::CGemsException("Component type is already registered!");
            }
            this->checkFailurePoint(failure_point::AFTER_REG_ID);
        } catch (...) {
            this->_typeToID.erase(typeID);
            this->_guidToID.erase(ComponentTraits<Component>::ID);
            this->_components.pop_back();
            throw;
        }
        ++this->_nextTypeID;
        return id;
    }

    template<CGemsECSComponent Component>
    std::optional<ComponentTypeID> CGemsECSComponentsRegistry::getTypeID() const {
        const std::type_index typeID = typeid(Component);
        if (const auto it = this->_typeToID.find(typeID); it != this->_typeToID.end()) {
            return it->second;
        }
        return std::nullopt;
    }
}
