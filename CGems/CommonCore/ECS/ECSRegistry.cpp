//
// Created by ded on 10.12.2026.
//

#include "ECSRegistry.h"

#include "ECSComponent.h"

namespace cgems::ecs::registry {
    bool ComponentMeta::needsSerialization() const {
        return hasAnyFlag(this->_componentFlags, ComponentFlags::Saveable | ComponentFlags::Replicated);
    }

    std::optional<ComponentGUID> CGemsECSComponentsRegistry::getTypeGUID(const ComponentTypeID id) const {
        if (const ComponentMeta* meta = this->getMetaByID(id); meta != nullptr) {
            return meta->_guid;
        }
        return std::nullopt;
    }

    std::optional<ComponentTypeID> CGemsECSComponentsRegistry::getTypeID(const ComponentGUID guid) const {
        if (const auto it = this->_guidToID.find(guid); it != this->_guidToID.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    const ComponentMeta* CGemsECSComponentsRegistry::getMetaByID(const ComponentTypeID id) const {
        if (id >= this->_components.size()) {
            return nullptr;
        }
        return &this->_components[id];
    }

    const ComponentMeta* CGemsECSComponentsRegistry::getMetaByGUID(const ComponentGUID guid) const {
        const auto it = this->_guidToID.find(guid);
        if (it == this->_guidToID.end()) {
            return nullptr;
        }
        const ComponentTypeID id = it->second;
        if (id >= this->_components.size()) {
            return nullptr;
        }
        return &this->_components[id];
    }
}
