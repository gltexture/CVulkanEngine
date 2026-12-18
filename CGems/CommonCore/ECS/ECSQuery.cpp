//
// Created by ded on 14.12.2026.
//

#include "ECSQuery.h"

namespace cgems::ecs::query {
    void CGemsQueryDescriptorBuilder::normalize(CGemsQueryDescriptor& descriptor) {
        std::ranges::sort(descriptor._required.begin(), descriptor._required.end());
        std::ranges::sort(descriptor._excluded.begin(), descriptor._excluded.end());
        std::ranges::sort(descriptor._access.begin(), descriptor._access.end(), [](const QueryComponentAccess& lhs, const QueryComponentAccess& rhs) {
            if (lhs._typeID != rhs._typeID) {
                return lhs._typeID < rhs._typeID;
            }
            return lhs._mode < rhs._mode;
        });
        for (auto& t : descriptor._anyOf) {
            std::ranges::sort(t.begin(), t.end());
            t.erase(std::ranges::unique(t).begin(), t.end());
        }
        std::ranges::sort(descriptor._anyOf);
        descriptor._required.erase(std::ranges::unique(descriptor._required).begin(), descriptor._required.end());
        descriptor._excluded.erase(std::ranges::unique(descriptor._excluded).begin(), descriptor._excluded.end());
        descriptor._access.erase(std::ranges::unique(descriptor._access).begin(), descriptor._access.end());
    }

    void CGemsQueryDescriptorBuilder::validate(const CGemsQueryDescriptor& descriptor) const {
        std::vector<registry::ComponentTypeID> intersection;
        std::ranges::set_intersection(descriptor._required, descriptor._excluded, std::back_inserter(intersection));
        if (!intersection.empty()) {
            throw exc::CGemsException("Query contains conflicting Required/Excluded filters");
        }

        for (std::size_t i = 1; i < descriptor._access.size(); ++i) {
            const auto& previous = descriptor._access[i - 1];
            const auto& current = descriptor._access[i];
            if (previous._typeID == current._typeID && previous._mode != current._mode) {
                throw exc::CGemsException("Query contains conflicting Read/Write filters");
            }
        }

        for (const auto& [_typeID, _mode] : descriptor._access) {
            if (std::ranges::binary_search(descriptor._excluded, _typeID)) {
                throw exc::CGemsException("Query accesses an excluded component");
            }
        }

        for (const auto& group : descriptor._anyOf) {
            if (group.empty()) {
                throw exc::CGemsException("Query contains an empty AnyOf group");
            }
            const bool hasAvailableComponent = std::ranges::any_of(group, [&descriptor](const registry::ComponentTypeID typeID) {
                    return !std::ranges::binary_search(descriptor._excluded, typeID);
                }
            );
            if (!hasAvailableComponent) {
                throw exc::CGemsException("Query contains an unsatisfiable AnyOf group");
            }
        }
    }
}
