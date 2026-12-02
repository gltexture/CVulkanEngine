//
// Created by ded on 24.09.2026.
//

#pragma once

#include <cstdint>
#include <memory>

#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkContext;
}

namespace cgems::client::render::vk {
    static constexpr uint32_t MAX_ANISOTROPY = 16;

    struct CGemsVkImage2DData {
        uint32_t _arrayLayers = 1;
        VkFormat _format = VK_FORMAT_R8G8B8A8_SRGB;
        uint32_t _mipLevels = 1;
        VkSampleCountFlagBits _sampleCount = VK_SAMPLE_COUNT_1_BIT;
        VmaAllocationCreateFlags _memFlags{};
        VkImageUsageFlags _memUsage{};
        VkExtent3D _extent{};
    };

    struct CGemsVkImage2DViewData {
        VkImageAspectFlags _aspectMask{};
        uint32_t _baseArrayLayer = 0;
        VkFormat _format{};
        uint32_t _layerCount = 1;
        uint32_t _mipLevels = 1;
        VkImageViewType _viewType = VK_IMAGE_VIEW_TYPE_2D;
    };

    struct CGemsVkSamplerInfo {
        VkSamplerAddressMode _addressMode;
        VkBorderColor _borderColor;
        float _mipLevels;
        bool _anisotropy;
    };

    class CGemsVkImage2D {
    public:
        CGemsVkImage2D(const CGemsVkContext& context, const CGemsVkImage2DData& imageData);

        ~CGemsVkImage2D();

        CLASS_NO_COPY(CGemsVkImage2D)

        CGemsVkImage2D(CGemsVkImage2D&& other) noexcept
            : _context(other._context), _vkImage(other._vkImage), _format(other._format), _mipLevels(other._mipLevels), _allocation(other._allocation), _vkExtent{other._vkExtent} {
            other._vkImage = VK_NULL_HANDLE;
            other._allocation = VK_NULL_HANDLE;
        }

        [[nodiscard]] VkImage vkImage() const {
            return _vkImage;
        }

        [[nodiscard]] const VkFormat& format() const {
            return _format;
        }

        [[nodiscard]] uint32_t mipLevels() const {
            return _mipLevels;
        }

        [[nodiscard]] VkExtent3D vkExtent3D() const {
            return _vkExtent;
        }

        [[nodiscard]] VkExtent2D vkExtent2D() const {
            return {
                .width = this->_vkExtent.width,
                .height = this->_vkExtent.height
            };
        }

    private:
        const CGemsVkContext& _context;
        VkImage _vkImage{};
        VkFormat _format{};
        uint32_t _mipLevels{};
        VmaAllocation _allocation{};
        VkExtent3D _vkExtent{};
    };

    class CGemsVkImage2DView {
    public:
        CGemsVkImage2DView(const CGemsVkContext& context, const CGemsVkImage2DViewData& imageViewData, const VkImage& vkImage, bool depthImage);

        ~CGemsVkImage2DView();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkImage2DView);

        CGemsVkImage2DView(CGemsVkImage2DView&& other) noexcept : _context{other._context}, _vkImage{other._vkImage}, _vkImageView{other._vkImageView} {
            other._vkImage = VK_NULL_HANDLE;
            other._vkImageView = VK_NULL_HANDLE;
        }

        [[nodiscard]] VkImage vkImage() const {
            return _vkImage;
        }

        [[nodiscard]] VkImageView vkImageView() const {
            return _vkImageView;
        }

        [[nodiscard]] bool depthImage() const {
            return _depthImage;
        }

    private:
        const CGemsVkContext& _context;
        VkImage _vkImage{};
        VkImageView _vkImageView{};
        bool _depthImage{};
    };

    class CGemsVkAttachment2D {
    public:
        CGemsVkAttachment2D(const CGemsVkContext& context, CGemsVkImage2D&& image, CGemsVkImage2DView&& view, bool depthAttachment);

        ~CGemsVkAttachment2D();

        CLASS_NO_COPY(CGemsVkAttachment2D)

        CGemsVkAttachment2D(CGemsVkAttachment2D&& other) noexcept = default;

        [[nodiscard]] const CGemsVkImage2D& image() const {
            return _image;
        }

        [[nodiscard]] const CGemsVkImage2DView& view() const {
            return _view;
        }

        [[nodiscard]] bool depthAttachment() const {
            return _depthAttachment;
        }

        static std::unique_ptr<CGemsVkAttachment2D> createSimpleAttachment(const CGemsVkContext& context, VkExtent3D vkExtent, VkFormat vkFormat, VkImageUsageFlags vkUsage);

    private:
        const CGemsVkContext& _context;
        CGemsVkImage2D _image;
        CGemsVkImage2DView _view;
        bool _depthAttachment;
    };

    class CGemsVkSampler {
    public:
        CGemsVkSampler(const CGemsVkContext& context, const CGemsVkSamplerInfo& samplerInfo);

        ~CGemsVkSampler();

        CLASS_NO_COPY(CGemsVkSampler)

        CGemsVkSampler(CGemsVkSampler&& other) noexcept : _context(other._context), _vkSampler(other._vkSampler) {
            other._vkSampler = VK_NULL_HANDLE;
        }

        [[nodiscard]] VkSampler vkSampler() const {
            return _vkSampler;
        }

    private:
        const CGemsVkContext& _context;
        VkSampler _vkSampler{};
    };

    namespace img_util {
        void imageBarrier(
            VkCommandBuffer commandBuffer,
            VkImage image,
            VkImageLayout oldLayout,
            VkImageLayout newLayout,
            VkPipelineStageFlags2 srcStageMask,
            VkPipelineStageFlags2 dstStageMask,
            VkAccessFlags2 srcAccessMask,
            VkAccessFlags2 dstAccessMask,
            uint32_t srcQueueFamilyIndex,
            uint32_t dstQueueFamilyIndex,
            VkImageAspectFlags aspectMask
        );

        void imageBarrier(
            VkCommandBuffer commandBuffer,
            VkImage image,
            VkImageLayout oldLayout,
            VkImageLayout newLayout,
            VkPipelineStageFlags2 srcStageMask,
            VkPipelineStageFlags2 dstStageMask,
            VkAccessFlags2 srcAccessMask,
            VkAccessFlags2 dstAccessMask,
            VkImageAspectFlags aspectMask
        );
    }
}
