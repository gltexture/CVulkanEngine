
cmake_minimum_required(VERSION 3.20)

project(CGems)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
include(CTest)

option(CGEMS_BUILD_TESTS "Build CGems tests" ${BUILD_TESTING})

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)

set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)

set(SHADERC_SKIP_TESTS ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)

set(TARGET_HELLO_WORLD OFF CACHE BOOL "" FORCE)
set(TARGET_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES OFF CACHE BOOL "" FORCE)
set(TARGET_PERFORMANCE_TEST OFF CACHE BOOL "" FORCE)
set(TARGET_VIEWER OFF CACHE BOOL "" FORCE)

if(CGEMS_BUILD_TESTS)
FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest
        GIT_TAG v1.18.0
        GIT_SHALLOW TRUE
)
endif()

FetchContent_Declare(
        glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG 1.0.3
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.5.1
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        SPIRV-Headers
        GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Headers.git
        GIT_TAG vulkan-sdk-1.4.363.0
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        SPIRV-Tools
        GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Tools.git
        GIT_TAG v2026.4
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        glslang
        GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git
        GIT_TAG vulkan-sdk-1.4.363.0
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        shaderc
        GIT_REPOSITORY https://github.com/google/shaderc.git
        GIT_TAG v2026.4
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        assimp
        GIT_REPOSITORY https://github.com/assimp/assimp.git
        GIT_TAG v6.0.5
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.12.0
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        vma
        GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
        GIT_TAG v3.5.0
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui
        GIT_TAG v1.93.0-docking
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        CrashCatch
        GIT_REPOSITORY https://github.com/keithpotz/CrashCatch
        GIT_TAG v1.6.0
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        JoltPhysics
        GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics
        GIT_TAG v5.7.0
        SOURCE_SUBDIR Build
        GIT_SHALLOW TRUE
)

FetchContent_Declare(
        fmt
        GIT_REPOSITORY https://github.com/fmtlib/fmt.git
        GIT_TAG 12.2.1
        GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(
        spdlog
        SPIRV-Headers
        SPIRV-Tools
        glslang
        shaderc
        glfw
        glm
        assimp
        json
        vma
        imgui
        CrashCatch
        JoltPhysics
        fmt
)

if(CGEMS_BUILD_TESTS)
    FetchContent_MakeAvailable(
            googletest
    )
endif()

add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
)

target_include_directories(imgui PUBLIC
        ${imgui_SOURCE_DIR}
)


find_package(Vulkan REQUIRED)

option(
        ENABLE_SANITIZERS
        "Enable AddressSanitizer and UndefinedBehaviorSanitizer"
        ON
)

if(ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
            $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
    )

    add_link_options(
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
    )
endif()


# Common target configuration


function(configure_engine_target target)

    target_compile_features(${target} PUBLIC
            cxx_std_23
    )

    target_compile_definitions(${target} PUBLIC
            GLM_FORCE_DEPTH_ZERO_TO_ONE

            $<$<CONFIG:Debug>:CGEMS_DEV_MODE>
            $<$<CONFIG:Debug>:CGEMS_DEBUG_MODE>

            $<$<CONFIG:RelWithDebInfo>:CGEMS_DEV_MODE>
            $<$<CONFIG:RelWithDebInfo>:CGEMS_DEBUG_MODE>

            GLM_ENABLE_EXPERIMENTAL
    )

    if(CGEMS_BUILD_TESTS)
        target_compile_definitions(${target} PUBLIC
                CGEMS_BUILD_TESTS
        )
    endif()

    target_compile_options(${target} PRIVATE
            $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU,Clang>>:-O3>
            $<$<AND:$<CONFIG:Release>,$<CXX_COMPILER_ID:GNU,Clang>>:-g>

            $<$<AND:$<CONFIG:RelWithDebInfo>,$<CXX_COMPILER_ID:GNU,Clang>>:-g>
            $<$<AND:$<CONFIG:Debug>,$<CXX_COMPILER_ID:GNU,Clang>>:-g>
    )

endfunction()


# Common API


add_library(cgems_common_api INTERFACE)

add_library(CGems::CommonAPI ALIAS cgems_common_api)

target_include_directories(cgems_common_api INTERFACE
        ${PROJECT_SOURCE_DIR}/CGems/common/api
)


# Common Core


add_library(cgems_common_core STATIC
        CGems/CommonCore/Utility/System.cpp
        CGems/CommonCore/Utility/Logging.h
        CGems/CommonCore/Utility/Logging.inl
        CGems/CommonCore/Utility/IO.cpp
        CGems/CommonCore/Utility/Functionality.cpp
        CGems/CommonCore/Utility/Exceptions.cpp
        CGems/CommonCore/Utility/Debug.h
        CGems/CommonCore/Utility/Debug.tpp
        CGems/CommonCore/Utility/Collections.hpp

        CGems/CommonCore/Physics/JoltCore.cpp
        CGems/CommonCore/Physics/JoltBodies.cpp
        CGems/CommonCore/ECS/ECSRegistry.cpp
        CGems/CommonCore/ECS/ECSRegistry.h
        CGems/CommonCore/ECS/ECSComponentFlags.h
        CGems/CommonCore/ECS/ECSSerialization.h
        CGems/CommonCore/ECS/ECSRegistry.tpp
        CGems/CommonCore/ECS/ECSStorage.cpp
        CGems/CommonCore/ECS/ECSStorage.h
        CGems/CommonCore/ECS/ECSArchetypes.cpp
        CGems/CommonCore/ECS/ECSArchetypes.h
        CGems/CommonCore/ECS/ECSEntity.h
        CGems/CommonCore/ECS/ECSWorld.cpp
        CGems/CommonCore/ECS/ECSWorld.h
        CGems/CommonCore/ECS/ECSEntity.cpp
        CGems/CommonCore/ECS/ECSQuery.cpp
        CGems/CommonCore/ECS/ECSQuery.h
        CGems/CommonCore/ECS/ECSQuery.tpp
        CGems/CommonCore/ECS/ECSBuffer.cpp
        CGems/CommonCore/ECS/ECSBuffer.h
        CGems/CommonCore/ECS/ECSComponent.h
        CGems/CommonCore/ECS/ECSTestFailurePoints.h
        CGems/CommonCore/Binary/BInaryOperations.cpp
        CGems/CommonCore/Binary/BInaryOperations.h
        CGems/CommonCore/ECS/ECSSerialization.cpp
)

add_library(CGems::CommonCore ALIAS cgems_common_core)

target_include_directories(cgems_common_core PUBLIC
        ${PROJECT_SOURCE_DIR}/CGems
        ${PROJECT_SOURCE_DIR}/libs
)

target_link_libraries(cgems_common_core
        PUBLIC
        CGems::CommonAPI
        glm::glm
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        CrashCatch
        Jolt
        fmt::fmt

        PRIVATE
        stdc++exp
)

configure_engine_target(cgems_common_core)

target_precompile_headers(cgems_common_core PRIVATE
        <glm/glm.hpp>
        <glm/gtc/matrix_transform.hpp>
        <glm/gtc/quaternion.hpp>
        <spdlog/spdlog.h>

        <vector>
        <array>
        <memory>
        <string>
        <string_view>
        <optional>
        <variant>
        <functional>
        <algorithm>
        <utility>
        <type_traits>
        <concepts>
        <cstdint>
        <cstddef>
        <cstring>
        <filesystem>
        <unordered_map>
        <unordered_set>
        <map>
        <set>
        <chrono>
        <thread>
        <mutex>
        <atomic>
        <format>
        <nlohmann/json.hpp>
)


# Client API


add_library(cgems_client_api INTERFACE
        CGems/ClientAPI/Scene/Camera/Camera.cpp
        CGems/ClientAPI/Scene/Camera/Camera.h)

add_library(CGems::ClientAPI ALIAS cgems_client_api)

target_include_directories(cgems_client_api INTERFACE
        ${PROJECT_SOURCE_DIR}/CGems
        ${PROJECT_SOURCE_DIR}/libs
)

target_link_libraries(cgems_client_api INTERFACE
        CGems::CommonAPI
        glm::glm
)


# Client Core


add_library(cgems_client_core STATIC
        CGems/ClientCore/Runtime.cpp

        CGems/ClientCore/Render/_Impl/stbi_impl.cpp
        CGems/ClientCore/Render/_Impl/stbiw_impl.cpp
        CGems/ClientCore/Render/_Impl/vma_impl.cpp

        CGems/ClientCore/Render/Vulkan/Buffers.cpp
        CGems/ClientCore/Render/Vulkan/Commands.cpp
        CGems/ClientCore/Render/Vulkan/Config.hpp
        CGems/ClientCore/Render/Vulkan/Descriptors.cpp
        CGems/ClientCore/Render/Vulkan/Extensions.cpp
        CGems/ClientCore/Render/Vulkan/Images.cpp
        CGems/ClientCore/Render/Vulkan/MemoryAllocation.cpp
        CGems/ClientCore/Render/Vulkan/Pipeline.cpp
        CGems/ClientCore/Render/Vulkan/RenderCore.cpp
        CGems/ClientCore/Render/Vulkan/Shader.cpp
        CGems/ClientCore/Render/Vulkan/SpecConstants.h
        CGems/ClientCore/Render/Vulkan/SpecConstants.tpp
        CGems/ClientCore/Render/Vulkan/Swapchain.cpp
        CGems/ClientCore/Render/Vulkan/Synchronization.cpp
        CGems/ClientCore/Render/Vulkan/Transformation.cpp

        CGems/ClientCore/Render/Scene/MultipleRenderTargets.cpp
        CGems/ClientCore/Render/Scene/Conveyor/RenderDeferredGeometryPass.cpp
        CGems/ClientCore/Render/Scene/Conveyor/RenderDeferredGeometryPassContext.cpp
        CGems/ClientCore/Render/Scene/Conveyor/RenderDeferredLightPass.cpp
        CGems/ClientCore/Render/Scene/Conveyor/RenderImGui.cpp
        CGems/ClientCore/Render/Scene/RenderLoop.cpp
        CGems/ClientCore/Render/Scene/Conveyor/RenderPostFX.cpp
        CGems/ClientCore/Render/Scene/RenderStructures.cpp
        CGems/ClientCore/Render/Scene/Conveyor/RenderSwapchain.cpp
        CGems/ClientCore/Render/Scene/SceneObjects.cpp

        CGems/ClientCore/Render/Debugging/ImGuiDebugWindow.cpp

        CGems/ClientCore/Render/Scene/Camera/Camera.cpp

        CGems/ClientCore/Render/GLFW/GLFWWindow.cpp

        CGems/ClientCore/Render/Assets/Textures.cpp
        CGems/ClientCore/Render/Assets/Shaders.cpp
        CGems/ClientCore/Render/Assets/Models.cpp

        CGems/ClientCore/Control/KeyMouseInput.cpp
        CGems/ClientCore/Control/KeyMouseHandling.cpp

        CGems/ClientCore/Cache/Cache.cpp
        CGems/ClientCore/Cache/CacheManager.cpp

        CGems/ClientAPI/API.cpp
        CGems/ClientAPI/Utility/IO.cpp
        CGems/ClientAPI/Input/Input.cpp
        CGems/ClientAPI/Entities/Entities.cpp
        CGems/ClientAPI/Handlers/Handlers.cpp
        CGems/ClientAPI/Cache/Cache.cpp
        CGems/ClientAPI/Assets/Assets.cpp
        CGems/ClientCore/Cache/CacheManager.cpp
        CGems/ClientCore/Cache/CacheManager.h
        CGems/ClientCore/ClientAPIBridge.cpp
        CGems/ClientCore/ClientAPIBridge.h

        CGems/ClientAPI/Scene/Camera/Camera.cpp
        CGems/ClientAPI/APIDefs.hpp
)

add_library(CGems::ClientCore ALIAS cgems_client_core)

target_include_directories(cgems_client_core PUBLIC
        ${PROJECT_SOURCE_DIR}/CGems
        ${PROJECT_SOURCE_DIR}/libs
)

target_link_libraries(cgems_client_core
        PUBLIC
        CGems::CommonCore
        CGems::ClientAPI
        Vulkan::Vulkan
        glfw
        imgui

        PRIVATE
        shaderc_combined
        assimp
        GPUOpen::VulkanMemoryAllocator
)

configure_engine_target(cgems_client_core)


# Server API


add_library(cgems_server_api INTERFACE)

add_library(CGems::ServerAPI ALIAS cgems_server_api)

target_include_directories(cgems_server_api INTERFACE
        ${PROJECT_SOURCE_DIR}/CGems/Server/API
)

target_link_libraries(cgems_server_api INTERFACE
        CGems::CommonAPI
)


# Server Core


add_library(cgems_server_core STATIC
        CGems/ServerCore/Runtime.cpp
        CGems/ServerCore/Runtime.h
        CGems/ServerCore/Simulation/PhysicsSimulation.cpp
        CGems/ServerCore/Simulation/PhysicsSimulation.h
        CGems/ServerCore/Service/ServerService.cpp
        CGems/ServerCore/Service/ServerService.h
        CGems/ServerAPI/API.cpp
        CGems/ServerAPI/API.h
)

add_library(CGems::ServerCore ALIAS cgems_server_core)

target_link_libraries(cgems_server_core PUBLIC
        CGems::CommonCore
        CGems::ServerAPI
)

target_include_directories(cgems_server_core PUBLIC
        ${PROJECT_SOURCE_DIR}/CGems
        ${PROJECT_SOURCE_DIR}/libs
)

configure_engine_target(cgems_server_core)


# Client Application


add_executable(client_app
        TestAPP/main.cpp
        TestAPP/TestGame.cpp
        TestAPP/TestGame.h
)

target_link_libraries(client_app PRIVATE
        CGems::ClientCore
)

add_executable(server_app
        TestSRV/main.cpp
)

target_link_libraries(server_app PRIVATE
        CGems::ServerCore
)

# Test
# Auto Tests
if(CGEMS_BUILD_TESTS)
    enable_testing()

    add_executable(cgems_common_auto_test
            CGems/AutoTest/ECSTests/ECSWorldSimpleTest.cpp
            CGems/AutoTest/ECSTests/ECSWorldExceptionTest.cpp
            CGems/AutoTest/ECSTests/ECSEntityComponentsTest.cpp
            CGems/AutoTest/ECSTests/ECSComponentsRegistryTest.cpp
            CGems/AutoTest/ECSTests/ECSArchetypeExceptionTest.cpp
            CGems/AutoTest/ECSTests/ECSQueryTest.cpp
            CGems/AutoTest/ECSTests/ECSQueryFilterTest.cpp
            CGems/AutoTest/ECSTests/ECSQueryAccessTests.cpp
            CGems/AutoTest/ECSTests/ECSQueryCacheTests.cpp
            CGems/AutoTest/ECSTests/ECSQueryNestedTests.cpp
            CGems/AutoTest/ECSTests/ECSCommandBuffer.cpp
            CGems/AutoTest/ECSTests/ECSSerializationTest.cpp
    )

    target_link_libraries(cgems_common_auto_test
            PRIVATE
            CGems::CommonCore
            GTest::gtest_main
    )

    target_include_directories(cgems_common_auto_test
            PRIVATE
            ${PROJECT_SOURCE_DIR}/CGems
            ${PROJECT_SOURCE_DIR}/libs
    )

    include(GoogleTest)
    gtest_discover_tests(cgems_common_auto_test)
endif()