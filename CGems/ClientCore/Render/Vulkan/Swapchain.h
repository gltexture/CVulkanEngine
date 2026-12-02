//
// Created by ded on 07.09.2026.
//

#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan.h>

#include "Images.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkPhysicalDevice;
    class CGemsVkQueue;
    class CGemsVkContext;
}

namespace cgems::client::render::sync {
    class CGemsVkSemaphore;
    class CGemsVkFence;
}

namespace cgems::client::render::vk {
    class CGemsVkSwapChain {
    public:
        CGemsVkSwapChain(const CGemsVkContext& context, const VkSurfaceKHR& vkSurface, const VkSurfaceCapabilitiesKHR& vkSurfaceCapabilities, const VkFormat& vkFormat, const VkColorSpaceKHR& vkColorSpace);

        ~CGemsVkSwapChain();

        CLASS_NO_COPY_NO_MOVE(CGemsVkSwapChain);

        [[nodiscard]] uint32_t acquireSwapChainNextImage(const sync::CGemsVkSemaphore& semaphore) const;

        [[nodiscard]] VkSwapchainKHR vkSwapChain() const {
            return _vkSwapChain;
        }

        [[nodiscard]] const std::vector<CGemsVkImage2DView>& imageViews() const {
            return _imageViews;
        }

        [[nodiscard]] uint32_t numImages() const {
            return _numImages;
        }

        [[nodiscard]] VkExtent2D vkExtent2D() const {
            return _vkSwapChainExtent;
        }

        [[nodiscard]] VkExtent3D vkExtent3D() const {
            return {this->vkExtent2D().width, this->vkExtent2D().height, 1};
        }

        [[nodiscard]] bool presentImage(const CGemsVkQueue& queue, const sync::CGemsVkSemaphore& renderCompleteSemaphore, const uint32_t& imageIndex) const;

    private:
        const CGemsVkContext& _context;
        VkExtent2D _vkSwapChainExtent{};
        uint32_t _numImages = UINT32_MAX;
        VkSwapchainKHR _vkSwapChain{};
        std::vector<CGemsVkImage2DView> _imageViews{};
    };

    class CGemsVkSurface {
    public:
        explicit CGemsVkSurface(const CGemsVkContext& context);

        ~CGemsVkSurface();

        CLASS_NO_COPY_NO_MOVE(CGemsVkSurface);

        [[nodiscard]] VkSurfaceKHR vkSurface() const {
            return _vkSurface;
        }

        [[nodiscard]] const VkSurfaceCapabilitiesKHR& vkSurfaceCapabilities() const {
            return _vkSurfaceCapabilities;
        }

        [[nodiscard]] const VkFormat& vkFormat() const {
            return _vkFormat;
        }

        [[nodiscard]] const VkColorSpaceKHR& vkColorSpace() const {
            return _vkColorSpace;
        }

    protected:
        static void calcSurfaceFormat(const CGemsVkPhysicalDevice& physical_device_data, const VkSurfaceKHR& vkSurface, VkFormat& vkFormat, VkColorSpaceKHR& vkColorSpace);

    private:
        const CGemsVkContext& _context;
        VkSurfaceKHR _vkSurface{};
        VkSurfaceCapabilitiesKHR _vkSurfaceCapabilities{};
        VkFormat _vkFormat{};
        VkColorSpaceKHR _vkColorSpace{};
    };
}
