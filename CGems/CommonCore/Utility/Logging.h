#pragma once

#include <filesystem>
#include <string>
#include <stacktrace>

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

    void error(const std::string& message,const std::stacktrace& stacktrace);

    template<typename... Args>
    void critical(const std::string& message, const Args&... args) noexcept;

    void init(const std::filesystem::path& logFolder, const std::string& logName);
}

#include "Logging.inl"
