//
// Created by ded on 10.12.2026.
//

#pragma once

#include <cstdint>

namespace cgems::ecs::registry {
    enum class ComponentFlags : std::uint32_t {
        None         = 0,
        Saveable     = 1u << 0,
        Replicated   = 1u << 1,
        Transient    = 1u << 2,
        TrackChanges = 1u << 3
    };

    [[nodiscard]] constexpr ComponentFlags operator|(ComponentFlags lhs,ComponentFlags rhs) noexcept {
        return static_cast<ComponentFlags>(static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
    }

    constexpr ComponentFlags operator&(ComponentFlags lhs,ComponentFlags rhs) noexcept {
        return static_cast<ComponentFlags>(static_cast<std::uint32_t>(lhs) &static_cast<std::uint32_t>(rhs));
    }

    constexpr ComponentFlags operator~(ComponentFlags flags) noexcept {
        return static_cast<ComponentFlags>(~static_cast<std::uint32_t>(flags));
    }

    constexpr ComponentFlags& operator^=(ComponentFlags& lhs, const ComponentFlags rhs) noexcept {
        return lhs = static_cast<ComponentFlags>(static_cast<uint32_t>(lhs) ^ static_cast<uint32_t>(rhs));
    }

    constexpr ComponentFlags& operator|=(ComponentFlags& lhs, const ComponentFlags rhs) noexcept {
        return lhs = lhs | rhs;
    }

    constexpr ComponentFlags& operator&=(ComponentFlags& lhs, const ComponentFlags rhs) noexcept {
        return lhs = lhs & rhs;
    }


    [[nodiscard]] constexpr bool isEmpty(const ComponentFlags flags) noexcept {
        return flags == ComponentFlags::None;
    }

    [[nodiscard]] constexpr bool hasFlag(const ComponentFlags flags, const ComponentFlags flag) noexcept {
        return (flags & flag) == flag;
    }

    [[nodiscard]] constexpr bool hasAnyFlag(const ComponentFlags flags, const ComponentFlags mask) noexcept {
        return (flags & mask) != ComponentFlags::None;
    }

    [[nodiscard]] constexpr bool hasAllFlags(const ComponentFlags flags, const ComponentFlags mask) noexcept {
        return hasFlag(flags, mask);
    }

    constexpr void setFlag(ComponentFlags& flags, const ComponentFlags flag) noexcept {
        flags |= flag;
    }

    constexpr void clearFlag(ComponentFlags& flags, const ComponentFlags flag) noexcept {
        flags &= ~flag;
    }

    constexpr void toggleFlag(ComponentFlags& flags, const ComponentFlags flag) noexcept {
        flags ^= flag;
    }
}
