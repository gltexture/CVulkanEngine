//
// Created by gltex on 19.12.2026.
//
#pragma once
#include <cstdint>

using ECSAutoTestFailurePoint = std::uint32_t;

namespace failure_point {
#ifdef CGEMS_BUILD_TESTS
    constexpr ECSAutoTestFailurePoint AFTER_ENTITY_MANAGER_CREATE = 1;
    constexpr ECSAutoTestFailurePoint AFTER_ARCHETYPE_ADD = 2;
    constexpr ECSAutoTestFailurePoint AFTER_ENTITY_LOCATION_INSERT = 3;

    constexpr ECSAutoTestFailurePoint AFTER_REGISTER_TYPE = 1;
    constexpr ECSAutoTestFailurePoint AFTER_REG_ID = 2;
    constexpr ECSAutoTestFailurePoint AFTER_META_INSERT = 3;

    constexpr ECSAutoTestFailurePoint AFTER_DESTINATION_ADD = 4;
    constexpr ECSAutoTestFailurePoint AFTER_DESTINATION_VALIDATION = 5;
    constexpr ECSAutoTestFailurePoint AFTER_COMPONENT_MIGRATION = 6;

    constexpr ECSAutoTestFailurePoint BEFORE_ENTITY_INSERT = 7;
#endif
}