#pragma once
#include <string>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>

#include "io.h"

namespace cgems::log {
    template<typename... Args>
    void trace(const std::string& message, const Args&... args) noexcept;

    template<typename... Args>
    void debug(const std::string& message, const Args&... args) noexcept;

    template<typename... Args>
    void info(const std::string& message, const Args&... args) noexcept;

    template<typename... Args>
    void warn(const std::string& message, const Args&... args) noexcept;

    template<typename... Args>
    void error(const std::string& message, const Args&... args) noexcept;

    template<typename... Args>
    void critical(const std::string& message, const Args&... args) noexcept;

    void init(const std::filesystem::path& logFolder, const std::string& logName);
}

#include "logging.inl"
