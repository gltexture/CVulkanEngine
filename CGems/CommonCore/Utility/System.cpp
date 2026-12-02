//
// Created by ded on 22.10.2026.
//

#include "System.h"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <functional>
#include <iostream>
#include <stacktrace>
#include <string>
#include <system_error>

#include "Exceptions.h"
#include "Logging.h"

namespace cgems::system {
    void executeWithExceptionHandling(const std::function<void()>& func) {
        log::debug("C++ standard: {}", __cplusplus);
        try {
            func();
        }
        catch (const exc::CGemsException& e) {
            log::error("CGemsException: {}", e.what());
            log::error("{}", e.getStacktrace());
            throw;
        }
        catch (const std::system_error& e) {
            log::error("System error: {}", e.what());
            log::error("Error code: {}", e.code().value());
            log::error("Error category: {}", e.code().category().name());
            log::error("Stacktrace:\n{}", std::stacktrace::current());
            throw;
        }
        catch (const std::exception& e) {
            log::error("Exception: {}", e.what());
            log::error("Stacktrace:\n{}", std::stacktrace::current());
            throw;
        }
    }

    void initializeExceptionHandling(const std::filesystem::path& crashFolder, const std::filesystem::path& logFolder, const std::string& logName) {
        std::set_terminate([] {
            try {
                if (const auto exception = std::current_exception()) {
                    try {
                        std::rethrow_exception(exception);
                    }
                    catch (const std::system_error& e) {
                        log::error("System error: {}", e.what());
                        log::error("Error code: {}", e.code().value());
                        log::error("Error category: {}", e.code().category().name());
                    }
                    catch (const std::exception& e) {
                        log::error("Unhandled exception: {}", e.what());
                    }
                    catch (...) {
                        log::error("Unknown exception");
                    }
                }
                log::error("Stacktrace:\n{}", std::stacktrace::current());
            }
            catch (...) {
                try {
                    std::cerr << "Fatal error: termination handler failed\n";
                    std::cerr << std::stacktrace::current() << '\n';
                }
                catch (...) {
                }
            }
            std::abort();
        });
        exc::crash::CCrashReporter::initialize(crashFolder);
        log::init(logFolder, logName);
        log::debug("Exception handling initialized");
    }
}
