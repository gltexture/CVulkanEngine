#pragma once

#include "Logging.h"

#include <chrono>
#include <ctime>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <fmt/format.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/rotating_file_sink.h>

#include "CommonCore/Utility/System.h"

namespace cgems::log {
    template<typename Func>
    void safeLog(Func&& func) noexcept {
        try {
            std::forward<Func>(func)();
        }
        catch (const std::exception& e) {
            try {
                std::cerr << "[Logging Error] " << e.what() << '\n';
            }
            catch (...) {
                // Logging fallback failed.
            }
        }
        catch (...) {
            try {
                std::cerr << "[Logging Error] Unknown exception\n";
            }
            catch (...) {
                // Logging fallback failed.
            }
        }
    }

    template<typename... Args>
void trace(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            const std::string formatted = fmt::vformat(message, fmt::make_format_args(args...));
            spdlog::trace(spdlog::string_view_t{formatted.data(), formatted.size()});
        });
    }

    template<typename... Args>
    void debug(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            const std::string formatted = fmt::vformat(message, fmt::make_format_args(args...));
            spdlog::debug(spdlog::string_view_t{formatted.data(), formatted.size()});
        });
    }

    template<typename... Args>
    void info(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            const std::string formatted = fmt::vformat(message, fmt::make_format_args(args...));
            spdlog::info(spdlog::string_view_t{formatted.data(), formatted.size()});
        });
    }

    template<typename... Args>
    void warn(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            const std::string formatted = fmt::vformat(message, fmt::make_format_args(args...));
            spdlog::warn(spdlog::string_view_t{formatted.data(), formatted.size()});
        });
    }

    template<typename... Args>
    void error(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            const std::string formatted = fmt::vformat(message, fmt::make_format_args(args...));
            spdlog::error(spdlog::string_view_t{formatted.data(), formatted.size()});
        });
    }

    template<typename... Args>
    void critical(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            const std::string formatted = fmt::vformat(message, fmt::make_format_args(args...));
            spdlog::critical(spdlog::string_view_t{formatted.data(), formatted.size()});
        });
    }

    inline void error(const std::string& message, const std::stacktrace& stacktrace) {
        std::ostringstream stream;
        stream << stacktrace;
        const std::string formatted = message + '\n' + stream.str();
        spdlog::error(spdlog::string_view_t{formatted.data(), formatted.size()});
    }

    inline void init(const std::filesystem::path& logFolder, const std::string& logName) {
        {
            const auto now = std::chrono::system_clock::now();
            const auto time = std::chrono::system_clock::to_time_t(now);

            std::ostringstream filename {};
            filename << "log_" << std::put_time(std::localtime(&time), "%Y-%m-%d_%H-%M-%S") << ".txt";

            const std::filesystem::path fileFullPath = logFolder / filename.str();

            std::vector<spdlog::sink_ptr> sinks{};
            const auto consoleSink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
            const auto fileSink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(fileFullPath.string(), 10 * 1024 * 1024, 5);

            sinks.push_back(consoleSink);
            sinks.push_back(fileSink);

            auto logger = std::make_shared<spdlog::logger>(logName, sinks.begin(), sinks.end());

            logger->set_level(spdlog::level::trace);
            if constexpr (system::debug_mode) {
                logger->set_level(spdlog::level::debug);
                logger->debug("Debug mode enabled");
            }
            logger->set_pattern(fmt::format("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [{}] [%t] %v", logName));
            logger->flush_on(spdlog::level::err);

            spdlog::set_default_logger(std::move(logger));
        }
    }
}
