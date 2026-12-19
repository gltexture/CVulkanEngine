//
// Created by gltex on 19.12.2026.
//
#pragma once
#include <cstdint>

using ECSAutoTestFailurePoint = std::uint32_t;

namespace failure_point {
    constexpr ECSAutoTestFailurePoint AFTER_ENTITY_MANAGER_CREATE = 1;
    constexpr ECSAutoTestFailurePoint AFTER_ARCHETYPE_ADD = 2;
    constexpr ECSAutoTestFailurePoint AFTER_ENTITY_LOCATION_INSERT = 3;
}