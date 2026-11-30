//
// Created by ded on 09.09.2026.
//

#pragma once
#include <memory>

#include "vulkan_render_cache.h"
#include "client/render/vulkan_commands.h"
#include "client/render/vulkan_synchronization.h"

namespace cgems::client::render::scene {
    namespace imgui {
        class CGemsVkImGuiRenderer;
    }

    namespace swapchain {
        class CGemsVkSwapchainRenderer;
    }

    namespace post {
        class CGemsVkPostFXRenderer;
    }

    namespace deferred {
        class CGemsVkSceneRenderer;
    }
}

namespace cgems::client::render::vk {
    class CGemsVkContext;
}

namespace cgems::client::render::loop {
    class CGemsVkRenderLoop {
    public:
        explicit CGemsVkRenderLoop(vk::CGemsVkContext& context);

        ~CGemsVkRenderLoop();

        CLASS_NO_COPY(CGemsVkRenderLoop)

        void runRenderLoop();

        [[nodiscard]] const std::vector<vk::CGemsVkCommandPool>& commandPools() const {
            return _commandPools;
        }

        [[nodiscard]] const std::vector<vk::CGemsVkCommandBuffer>& commandBuffers() const {
            return _commandBuffers;
        }

        [[nodiscard]] const std::vector<sync::CGemsVkFence>& fences() const {
            return _fences;
        }

        [[nodiscard]] const std::vector<sync::CGemsVkSemaphore>& presentationCompleteSemaphores() const {
            return _presentationCompleteSemaphores;
        }

        [[nodiscard]] const std::vector<sync::CGemsVkSemaphore>& renderCompleteSemaphores() const {
            return _renderCompleteSemaphores;
        }

        [[nodiscard]] uint32_t currentFrame() const noexcept {
            return _currentFrame;
        }

        [[nodiscard]] const vk::CGemsVkQueue& graphicsQueue() const {
            return *_graphicsQueue;
        }

        [[nodiscard]] const vk::CGemsVkQueue& presentQueue() const {
            return *_presentationQueue;
        }


        [[nodiscard]] const cache::CGemsCacheCollection& caches() const {
            return _caches;
        }

        [[nodiscard]] cache::CGemsCacheCollection& caches() {
            return _caches;
        }

        [[nodiscard]] const vk::CGemsVkDescriptorAllocator& descriptorAllocator() const {
            return _descriptorAllocator;
        }

        [[nodiscard]] vk::CGemsVkDescriptorAllocator& descriptorAllocator() {
            return _descriptorAllocator;
        }


        [[nodiscard]] const scene::deferred::CGemsVkSceneRenderer& deferredSceneRenderer() const {
            return *_deferredSceneRenderer;
        }

        [[nodiscard]] const scene::post::CGemsVkPostFXRenderer& postSceneRenderer() const {
            return *_postSceneRenderer;
        }

        [[nodiscard]] const scene::swapchain::CGemsVkSwapchainRenderer& swapchainSceneRenderer() const {
            return *_swapchainSceneRenderer;
        }

        [[nodiscard]] const scene::imgui::CGemsVkImGuiRenderer& imguiSceneRenderer() const {
            return *_imguiSceneRenderer;
        }

        [[nodiscard]] bool shouldBeResized() const {
            return _shouldBeResized;
        }

        void resize();

    protected:
        static void recordingStart(const vk::CGemsVkCommandPool& commandPool, const vk::CGemsVkCommandBuffer& commandBuffer);

        static void recordingStop(const vk::CGemsVkCommandBuffer& commandBuffer);

        void waitForFence() const;

        void submit(const vk::CGemsVkCommandBuffer& commandBuffer, const uint32_t& imageIndex) const;

    private:
        vk::CGemsVkContext& _context;
        std::vector<vk::CGemsVkCommandPool> _commandPools{};
        std::vector<vk::CGemsVkCommandBuffer> _commandBuffers{};
        std::vector<sync::CGemsVkFence> _fences{};
        std::vector<sync::CGemsVkSemaphore> _presentationCompleteSemaphores{};
        std::vector<sync::CGemsVkSemaphore> _renderCompleteSemaphores{};
        uint32_t _currentFrame{0};
        std::unique_ptr<vk::CGemsVkQueue> _graphicsQueue;
        std::unique_ptr<vk::CGemsVkQueue> _presentationQueue;

        cache::CGemsCacheCollection _caches;
        vk::CGemsVkDescriptorAllocator _descriptorAllocator;

        std::unique_ptr<scene::deferred::CGemsVkSceneRenderer> _deferredSceneRenderer;
        std::unique_ptr<scene::post::CGemsVkPostFXRenderer> _postSceneRenderer;
        std::unique_ptr<scene::swapchain::CGemsVkSwapchainRenderer> _swapchainSceneRenderer;
        std::unique_ptr<scene::imgui::CGemsVkImGuiRenderer> _imguiSceneRenderer;

        bool _shouldBeResized{false};
        uint32_t _presentationQueueFamilyIndex {};
        uint32_t _graphicsQueueFamilyIndex {};
    };

    extern std::unique_ptr<CGemsVkRenderLoop> RenderLoop;

    void createRendering(vk::CGemsVkContext& context);

    void runRendering();

    void destroyRendering();
}
