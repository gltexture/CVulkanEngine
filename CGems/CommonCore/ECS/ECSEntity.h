//
// Created by ded on 11.12.2026.
//

#pragma once

#include <cstdint>

#include "CommonCore/Utility/System.h"

#ifdef CGEMS_BUILD_TESTS
namespace cgems::ecs::world {
    class ECSWorldExceptionTest;
}
#endif

namespace cgems::ecs::entity {
    using EntityIndex = std::size_t;

    struct EntityID {
        EntityIndex _index{};
        std::uint32_t _generation{};
        std::size_t _worldId{};

        auto operator<=>(const EntityID&) const = default;
    };

    class CGemsECSEntityManager {
    public:
        CGemsECSEntityManager() = default;
        ~CGemsECSEntityManager() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsECSEntityManager);

        void reserveFreeIndex() {
            this->_freeIndices.reserve(this->_freeIndices.size() + 1);
        }

        [[nodiscard]] size_t size() const noexcept {
            return this->_entities.size();
        }

        EntityID createEntity(std::size_t worldId);
        bool removeEntity(const EntityID& entityId);

        [[nodiscard]] bool hasEntity(const EntityID& entityId) const noexcept;

    private:
#ifdef CGEMS_BUILD_TESTS
        friend class world::ECSWorldExceptionTest;
#endif

        struct EntityRecord {
            std::uint32_t _generation {};
            bool _active {};
        };

        std::vector<EntityRecord> _entities;
        std::vector<std::size_t> _freeIndices;
    };
}
