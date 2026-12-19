//
// Created by ded on 10.12.2026.
//

#include "ECSRegistry.h"

#include "ECSComponent.h"

namespace cgems::ecs::registry {
    std::optional<ComponentTypeID> CGemsComponentsRegistry::getTypeID(const ComponentGUID guid) const {
        if (const auto it = this->_guidToID.find(guid); it != this->_guidToID.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    const ComponentMeta* CGemsComponentsRegistry::getMetaID(const ComponentTypeID id) const {
        if (id >= this->_components.size()) {
            return nullptr;
        }
        return &this->_components[id];
    }

    const ComponentMeta* CGemsComponentsRegistry::getMetaGUID(const ComponentGUID guid) const {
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
