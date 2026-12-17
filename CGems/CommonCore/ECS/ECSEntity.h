//
// Created by ded on 11.12.2026.
//

#pragma once

#include <cstdint>

#include "ECSWorld.h"
#include "CommonCore/Utility/System.h"

namespace cgems::ecs::entity {
    using EntityIndex = std::size_t;

    struct EntityID {
        EntityIndex _index{};
        std::uint32_t _generation{};
        std::size_t _worldId{};

        auto operator<=>(const EntityID&) const = default;
    };

    class CGemsEntityManager {
    public:
        CGemsEntityManager() = default;
        ~CGemsEntityManager() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsEntityManager);

        EntityID createEntity(std::size_t worldId);
        bool removeEntity(const EntityID& entityId);

        bool hasEntity(const EntityID& entityId) const noexcept;

    private:
        struct EntityRecord {
            std::uint32_t _generation {};
            bool _active {};
        };

        std::vector<EntityRecord> _entities;
        std::vector<std::size_t> _freeIndices;
    };
}
