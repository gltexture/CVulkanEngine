//
// Created by ded on 22.10.2026.
//

#pragma once

#include <functional>
#include <filesystem>

namespace cgems::system {
#define CLASS_NO_COPY(Type) \
Type(const Type&) = delete; \
Type& operator=(const Type&) = delete;

#define CLASS_NO_COPY_NO_MOVE(Type) \
Type(const Type&) = delete; \
Type& operator=(const Type&) = delete; \
Type(Type&&) = delete; \
Type& operator=(Type&&) = delete;

#define CLASS_NO_COPY_NO_MOVEASSIGN(Type) \
Type(const Type&) = delete; \
Type& operator=(const Type&) = delete; \
Type& operator=(Type&&) = delete;

#define CLASS_DEFAULT_COPY_DEFAULT_MOVE(Type) \
Type(const Type&) = default; \
Type& operator=(const Type&) = default; \
Type(Type&&) = default; \
Type& operator=(Type&&) = default;


#define PIMPL(Type) \
struct Impl; \
explicit Type(std::unique_ptr<Impl> impl); \
std::unique_ptr<Impl> _impl;

#define PIMPL_EMPTY_CONSTRUCTOR(Type) \
Type(); \
struct Impl; \
std::unique_ptr<Impl> _impl;

    enum OSType {
        MAC,
        WIN,
        LINUX,
        UNDEFINED
    };

#if defined(_WIN32)
    inline constexpr OSType osType = WIN;
#elif defined(__linux__)
    inline constexpr OSType osType = LINUX;
#elif defined(__APPLE__)
    inline constexpr OSType osType = MAC;
#else
    inline constexpr OSType osType = UNDEFINED;
#endif

#if defined(CGEMS_DEBUG_MODE)
    inline constexpr bool debug_mode = true;
#else
    inline constexpr bool debug_mode = false;
#endif

    void executeWithExceptionHandling(const std::function<void()> &func);
    void initializeExceptionHandling(const std::filesystem::path& crashFolder, const std::filesystem::path& logFolder, const std::string& logName);

    constexpr bool checkOS(const OSType osTypeToCheck) {
        return osTypeToCheck == osType;
    }
}
