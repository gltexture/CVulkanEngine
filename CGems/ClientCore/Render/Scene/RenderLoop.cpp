//
// Created by ded on 09.09.2026.
//

#include "RenderLoop.h"

#include <GLFW/glfw3.h>

#include "ClientAPI/Assets/Assets_Impl.hpp"
#include "ClientCore/ClientAPIBridge.h"
#include "ClientCore/Render/Vulkan/Config.hpp"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Swapchain.h"

#include "ClientCore/Render/Scene/RenderDeferred.h"
#include "ClientCore/Render/Scene/RenderPostFX.h"
#include "ClientCore/Render/Scene/RenderSwapchain.h"
#include "ClientCore/Render/Scene/RenderImGui.h"
#include "ClientCore/Render/GLFW/GLFWWindow.h"
#include "ClientCore/Runtime.h"
#include "ClientCore/Render/Debugging/ImGuiDebugWindow.h"

#include "CommonCore/Utility/Exceptions.h"

namespace cgems::client::render::loop {

    CGemsVkRenderLoop::CGemsVkRenderLoop(vk::CGemsVkContext& context) : _context{context}, _cacheManager{context}, _descriptorAllocator{context} {
        this->_graphicsQueueFamilyIndex = vk::util::findQueueFamilyIndex(context, vk::CGemsVkQueueFamilyBitMasks::GRAPHICS);
        this->_presentationQueueFamilyIndex = vk::util::findQueueFamilyIndex(context, vk::CGemsVkQueueFamilyBitMasks::PRESENT);

        if (this->_graphicsQueueFamilyIndex == UINT32_MAX) {
            throw exc::CGemsException("Graphics queue family index not found in registry");
        }
        if (this->_presentationQueueFamilyIndex == UINT32_MAX) {
            throw exc::CGemsException("Presentation queue family index not found in registry");
        }

        {
            this->_commandPools.reserve(renderConfig::MAX_FRAMES_IN_FLIGHT);
            this->_commandBuffers.reserve(renderConfig::MAX_FRAMES_IN_FLIGHT);
            this->_fences.reserve(renderConfig::MAX_FRAMES_IN_FLIGHT);
            this->_presentationCompleteSemaphores.reserve(renderConfig::MAX_FRAMES_IN_FLIGHT);
            this->_renderCompleteSemaphores.reserve(this->_context.swapChain().numImages());

            for (uint32_t i = 0; i < renderConfig::MAX_FRAMES_IN_FLIGHT; ++i) {
                this->_commandPools.emplace_back(this->_context, this->_graphicsQueueFamilyIndex, false);
                this->_commandBuffers.emplace_back(this->_context, this->_commandPools.back(), true, true);
                this->_fences.emplace_back(this->_context, true);
                this->_presentationCompleteSemaphores.emplace_back(this->_context);
            }

            for (uint32_t i = 0; i < this->_context.swapChain().numImages(); ++i) {
                this->_renderCompleteSemaphores.emplace_back(this->_context);
            }
        }


        {
            ApiBridge->callPreloadRegistry();
            ApiBridge->initializeAssetCache({this->_cacheManager.caches()});
        }

        {
            this->_graphicsQueue = std::make_unique<vk::CGemsVkQueue>(this->_context, this->_graphicsQueueFamilyIndex, 0);
            this->_presentationQueue = std::make_unique<vk::CGemsVkQueue>(this->_context, this->_presentationQueueFamilyIndex, 0);
        }

        {
            for (const auto& t : ApiBridge->getPreloadRegistry()._impl->_modelRequests) {
                this->_cacheManager.addModelPreloadRequest(cache::manager::CGemsModelPreloadRequest(t));
            }
            for (const auto& t : ApiBridge->getPreloadRegistry()._impl->_textureRequests) {
                this->_cacheManager.addTexturePreloadRequest(cache::manager::CGemsTexturePreloadRequest(t));
            }
            this->_cacheManager.loadRequestsIntoCache(*this->_graphicsQueue);
        }

        {
            this->_deferredSceneRenderer = std::make_unique<scene::deferred::CGemsVkSceneRenderer>(context, this->_descriptorAllocator, this->_cacheManager);
            this->_postSceneRenderer = std::make_unique<scene::post::CGemsVkPostFXRenderer>(context, this->_descriptorAllocator, this->_deferredSceneRenderer->lightPassRendering().colorAttachment());
            this->_swapchainSceneRenderer = std::make_unique<scene::swapchain::CGemsVkSwapchainRenderer>(context, this->_descriptorAllocator, this->_postSceneRenderer->colorAttachment());
            this->_imguiSceneRenderer = std::make_unique<scene::imgui::CGemsVkImGuiRenderer>(context, *this->_graphicsQueue, this->_descriptorAllocator, this->_postSceneRenderer->colorAttachment(), this->_cacheManager);
        }

        {
            if constexpr (system::debug_mode) {
                debug::imgui::createDebugImguiRenderer(context, this->_descriptorAllocator, this->_deferredSceneRenderer->geometryPassRendering().multipleRenderTargets());
            }
        }
    }

    CGemsVkRenderLoop::~CGemsVkRenderLoop() {
        if constexpr (system::debug_mode) {
            debug::imgui::destroyDebugImguiRenderer();
        }
    }

    void CGemsVkRenderLoop::tickRenderLoop(const double deltaTime) {
        const vk::CGemsVkCommandPool& commandPool = this->_commandPools[this->_currentFrame];
        const vk::CGemsVkCommandBuffer& commandBuffer = this->_commandBuffers[this->_currentFrame];

        this->waitForFence();
        recordingStart(commandPool, commandBuffer);

        const uint32_t imageIndex = this->_context.swapChain().acquireSwapChainNextImage(this->_presentationCompleteSemaphores[this->_currentFrame]);
        if (this->_shouldBeResized || imageIndex == UINT32_MAX) {
            recordingStop(commandBuffer);
            this->resize();
            return;
        }

        {
            this->_deferredSceneRenderer->renderScene(commandBuffer, this->_currentFrame);
            this->_postSceneRenderer->renderPostFX(commandBuffer, this->_deferredSceneRenderer->lightPassRendering().colorAttachment());
            this->_imguiSceneRenderer->renderImGui(commandBuffer, this->_postSceneRenderer->colorAttachment(), this->_currentFrame);
            this->_swapchainSceneRenderer->renderSwapchain(commandBuffer, this->_postSceneRenderer->colorAttachment(), imageIndex, this->_graphicsQueueFamilyIndex, this->_presentationQueueFamilyIndex);
        }

        recordingStop(commandBuffer);
        this->submit(commandBuffer, imageIndex);

        this->_shouldBeResized = this->_context.swapChain().presentImage(*this->_presentationQueue, this->_renderCompleteSemaphores[imageIndex], imageIndex);
        this->_currentFrame = (this->_currentFrame + 1) % renderConfig::MAX_FRAMES_IN_FLIGHT;
    }

    void CGemsVkRenderLoop::resize() {
        if (const glm::vec2 windowSize = this->_context.glfwWindow().size(); windowSize.x * windowSize.y <= 0) {
            return;
        }
        this->_context.device().deviceWaitIdle();
        this->_context.resize();

        this->_renderCompleteSemaphores.clear();
        this->_presentationCompleteSemaphores.clear();

        for (uint32_t i = 0; i < renderConfig::MAX_FRAMES_IN_FLIGHT; ++i) {
            this->_presentationCompleteSemaphores.emplace_back(this->_context);
        }

        for (uint32_t i = 0; i < this->_context.swapChain().numImages(); ++i) {
            this->_renderCompleteSemaphores.emplace_back(this->_context);
        }

        this->_deferredSceneRenderer->onResize();
        this->_postSceneRenderer->onResize(this->_deferredSceneRenderer->lightPassRendering().colorAttachment());
        this->_imguiSceneRenderer->onResize(this->_postSceneRenderer->colorAttachment());
        this->_swapchainSceneRenderer->onResize(this->_postSceneRenderer->colorAttachment());
        
        this->_shouldBeResized = false;
    }

    void CGemsVkRenderLoop::recordingStart(const vk::CGemsVkCommandPool& commandPool, const vk::CGemsVkCommandBuffer& commandBuffer) {
        commandPool.reset();
        commandBuffer.beginRecording();
    }

    void CGemsVkRenderLoop::recordingStop(const vk::CGemsVkCommandBuffer& commandBuffer) {
        commandBuffer.endRecording();
    }

    void CGemsVkRenderLoop::waitForFence() const {
        this->_fences[this->_currentFrame].wait();
    }

    void CGemsVkRenderLoop::submit(const vk::CGemsVkCommandBuffer& commandBuffer, const uint32_t& imageIndex) const {
        const sync::CGemsVkFence& fence = this->_fences[this->_currentFrame];
        fence.reset();
        const VkCommandBufferSubmitInfo commands{
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = commandBuffer.vkCommandBuffer()
        };
        const VkSemaphoreSubmitInfo waitSemaphores{
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = this->_presentationCompleteSemaphores[this->_currentFrame].vkSemaphore(),
            .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
        };
        const VkSemaphoreSubmitInfo signalSemaphores{
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = this->_renderCompleteSemaphores[imageIndex].vkSemaphore(),
            .stageMask = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT
        };
        const std::vector v_commandSubmitInfos{commands};
        const std::vector v_waitSemaphores{waitSemaphores};
        const std::vector v_signalSemaphores{signalSemaphores};
        this->_graphicsQueue->submitQueue(v_commandSubmitInfos, &v_waitSemaphores, &v_signalSemaphores, &fence);
    }

    std::unique_ptr<CGemsVkRenderLoop> RenderLoop;

    void createRendering(vk::CGemsVkContext& context) {
        RenderLoop = std::make_unique<CGemsVkRenderLoop> (context);
    }

    void runRendering(const double deltaTime) {
        if (RenderLoop != nullptr) {
            RenderLoop->tickRenderLoop(deltaTime);
        }
    }

    void destroyRendering() {
        if (RenderLoop != nullptr) {
            RenderLoop.reset();
        }
    }
}
