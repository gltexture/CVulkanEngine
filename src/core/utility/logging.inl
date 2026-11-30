#pragma once
#include "logging.h"
#include <spdlog/spdlog.h>

#include <string>
#include <utility>
#include <exception>
#include <iostream>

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
            spdlog::trace(fmt::runtime(message), args...);
        });
    }

    template<typename... Args>
    void debug(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            spdlog::debug(fmt::runtime(message), args...);
        });
    }

    template<typename... Args>
    void info(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            spdlog::info(fmt::runtime(message), args...);
        });
    }

    template<typename... Args>
    void warn(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            spdlog::warn(fmt::runtime(message), args...);
        });
    }

    template<typename... Args>
    void error(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            spdlog::error(fmt::runtime(message), args...);
        });
    }

    template<typename... Args>
    void critical(const std::string& message, const Args&... args) noexcept {
        safeLog([&] {
            spdlog::critical(fmt::runtime(message), args...);
        });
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
