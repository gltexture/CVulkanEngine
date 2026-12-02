//
// Created by ded on 14.11.2026.
//

#pragma once

#include <source_location>
#include <utility>

#include <fmt/format.h>

#include "Exceptions.h"
#include "Logging.h"

#ifdef NDEBUG
    #define CGEMS_ASSERT(expression) ((void)0)
#else
    #define CGEMS_ASSERT(expression) assert(expression)
#endif

namespace cgems::DEBUG {
    template <typename... Args>
    bool CHECK(const std::source_location location, const bool condition, const fmt::format_string<Args...> message, Args&&... args) {
        if (condition) {
            return true;
        }
        log::error("[File: {}, Line: {}, Function: {}]", location.file_name(), location.line(), location.function_name());
        log::error("{}", fmt::format(message, std::forward<Args>(args)...));
        return false;
    }

    template <typename... Args>
    void ASSERT(const std::source_location location, const bool condition, const fmt::format_string<Args...> message, Args&&... args) {
        CGEMS_ASSERT(condition);
        if (condition) {
            return;
        }
        log::error("[File: {}, Line: {}, Function: {}]", location.file_name(), location.line(), location.function_name());
        throw exc::CGemsException(fmt::format(message, std::forward<Args>(args)...));
    }
}