#include "ClientCore/Runtime.h"

#include <memory>
#include <utility>

#include "CommonCore/Utility/Logging.h"
#include "ClientAPIBridge.h"
#include "Control/KeyMouseInput.h"
#include "Render/GLFW/GLFWWindow.h"
#include "Render/Scene/RenderLoop.h"
#include "Render/Vulkan/RenderCore.h"

namespace cgems::client {
    std::unique_ptr<api::bridge::CGemsClientAPIBridge> ApiBridge{};

    CGemsClientRuntime::CGemsClientRuntime(std::unique_ptr<api::IClientGame> clientGame, api::CClientRuntimeSettings data)
        : _engineData(std::move(data)) {
        log::info("Initializing client runtime {}", data._title);
        ApiBridge = std::make_unique<api::bridge::CGemsClientAPIBridge>(std::move(clientGame));
        this->_glfwWindow = std::make_unique<window::CGemsGlfwWindow>(data);
        this->_input = std::make_unique<input::CGemsInput>(*this->_glfwWindow);
        ApiBridge->initializeClientInput(*this->_input);
        {
            constexpr vk::CGemsVkContextBuildData contextBuildData{
                system::debug_mode
            };

            constexpr vk::CGemsVkInstanceBuildData instanceBuildData{
                {},
                {}
            };

            const vk::CGemsVkPhysicalDeviceBuildData physicalDeviceBuildData{
                {},
                {vk::EXT_VK_KHR_SWAPCHAIN_EXTENSION_NAME()}
            };

            const vk::CGemsVkLogicalDeviceBuildData logicalDeviceBuildData{
                std::vector<vk::CGemsQueueFamilyCreationRequest>{
                    {
                        ._bitMask = vk::CGemsVkQueueFamilyBitMasks::GRAPHICS,
                        ._queueCount = 1,
                        ._priorities = {1.0f}
                    },
                    {
                        ._bitMask = vk::CGemsVkQueueFamilyBitMasks::PRESENT,
                        ._queueCount = 1,
                        ._priorities = {1.0f}
                    },
                    {
                        ._bitMask = vk::CGemsVkQueueFamilyBitMasks::TRANSFER,
                        ._queueCount = 1,
                        ._priorities = {1.0f}
                    },
                }
            };

            this->_vkContext = std::make_unique<vk::CGemsVkContext>(
                *this->_glfwWindow,
                contextBuildData,
                instanceBuildData,
                physicalDeviceBuildData,
                logicalDeviceBuildData
            );
        }
        this->_renderLoop = std::make_unique<render::CGemsRenderLoop>(*this->_vkContext, *this->_input);
        this->runClientLoop();
        this->_initialized = true;
    }

    CGemsClientRuntime::~CGemsClientRuntime() {
        if (!this->_initialized) {
            return;
        }
        this->_vkContext->device().deviceWaitIdle();
        ApiBridge.reset();
        this->_initialized = false;
    }

    void CGemsClientRuntime::runClientLoop() const {
        log::info("Running client loop");
        while (!this->_glfwWindow->shouldBeClosed()) {
            static double TotalTime = 0.0f;
            static double LastTime = glfwGetTime();
            const double Time = glfwGetTime();
            const double DeltaTime = Time - LastTime;
            LastTime = Time;
            TotalTime += DeltaTime;
            CGemsRuntimeContext context = {
                ._input = *this->_input,
                ._window = *this->_glfwWindow,
                ._deltaTime = DeltaTime,
                ._totalTime = TotalTime
            };
            this->_input->update(DeltaTime);
            this->_renderLoop->tickRenderLoop(context);
        }
    }
}