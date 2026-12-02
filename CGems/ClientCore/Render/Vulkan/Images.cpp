//
// Created by ded on 24.09.2026.
//

#include "Images.h"

#include <utility>

#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/MemoryAllocation.h"
#include "CommonCore/Utility/Debug.h"

namespace cgems::client::render::vk {
    CGemsVkImage2D::CGemsVkImage2D(const CGemsVkContext& context, const CGemsVkImage2DData& imageData)
        : _context{context}, _format{imageData._format}, _mipLevels{imageData._mipLevels}, _vkExtent{imageData._extent} {
        const VkImageCreateInfo vkImageCreateInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = imageData._format,
            .extent = imageData._extent,
            .mipLevels = imageData._mipLevels,
            .arrayLayers = imageData._arrayLayers,
            .samples = imageData._sampleCount,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = imageData._memUsage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        };

        const VmaAllocationCreateInfo vmaAllocationCreateInfo {
            .flags = imageData._memFlags,
            .usage = VMA_MEMORY_USAGE_AUTO,
            .priority = 1.0f
        };
        util::vkCheck(vmaCreateImage(context.device().vkMemoryAllocator().vmaAllocator(), &vkImageCreateInfo, &vmaAllocationCreateInfo, &this->_vkImage, &this->_allocation, nullptr), "Failed to create image");
    }

    CGemsVkImage2D::~CGemsVkImage2D() {
        if (this->_vkImage != VK_NULL_HANDLE) {
            vmaDestroyImage(this->_context.device().vkMemoryAllocator().vmaAllocator(), this->_vkImage, this->_allocation);
            this->_vkImage = VK_NULL_HANDLE;
            this->_allocation = VK_NULL_HANDLE;
        }
    }

    CGemsVkImage2DView::CGemsVkImage2DView(const CGemsVkContext& context, const CGemsVkImage2DViewData& imageViewData, const VkImage& vkImage, const bool depthImage) : _context{context}, _depthImage{depthImage} {
        const VkImageViewCreateInfo image_view_create_info{
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = vkImage,
            .viewType = imageViewData._viewType,
            .format = imageViewData._format,
            .subresourceRange{
                .aspectMask = imageViewData._aspectMask,
                .baseMipLevel = 0,
                .levelCount = imageViewData._mipLevels,
                .baseArrayLayer = imageViewData._baseArrayLayer,
                .layerCount = imageViewData._layerCount
            }
        };
        util::vkCheck(vkCreateImageView(this->_context.device().vkDevice(), &image_view_create_info, nullptr, &this->_vkImageView), "Failed to createImageView image view");
        this->_vkImage = vkImage;
    }

    CGemsVkImage2DView::~CGemsVkImage2DView() {
        if (this->_vkImageView != VK_NULL_HANDLE) {
            vkDestroyImageView(this->_context.device().vkDevice(), this->_vkImageView, nullptr);
            this->_vkImageView = VK_NULL_HANDLE;
        }
    }

    CGemsVkAttachment2D::CGemsVkAttachment2D(const CGemsVkContext& context, CGemsVkImage2D&& image, CGemsVkImage2DView&& view, const bool depthAttachment)
        : _context{context}, _image(std::move(image)), _view(std::move(view)), _depthAttachment(depthAttachment) {
    }

    CGemsVkAttachment2D::~CGemsVkAttachment2D() = default;

    std::unique_ptr<CGemsVkAttachment2D> CGemsVkAttachment2D::createSimpleAttachment(const CGemsVkContext& context, const VkExtent3D vkExtent, const VkFormat vkFormat, const VkImageUsageFlags vkUsage) {
        const CGemsVkImage2DData imageData {
            ._format = vkFormat,
            ._memFlags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
            ._memUsage = vkUsage | VK_IMAGE_USAGE_SAMPLED_BIT,
            ._extent = vkExtent
        };

        CGemsVkImage2D image{context, imageData};

        const bool colorAttachment = (vkUsage & VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT) != 0;
        const bool depthAttachment = (vkUsage & VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0;

        DEBUG::ASSERT(colorAttachment != depthAttachment, "Attachment must have exactly one attachment type");

        const VkImageAspectFlags aspectMask = depthAttachment ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;

        const CGemsVkImage2DViewData imageViewData {
            ._aspectMask = aspectMask,
            ._format = image.format()
        };

        CGemsVkImage2DView view{context, imageViewData, image.vkImage(), depthAttachment};

        return std::make_unique<CGemsVkAttachment2D>(context, std::move(image), std::move(view), depthAttachment);
    }

    CGemsVkSampler::CGemsVkSampler(const CGemsVkContext& context, const CGemsVkSamplerInfo& samplerInfo) : _context{context} {
        VkSamplerCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter = VK_FILTER_NEAREST,
            .minFilter = VK_FILTER_NEAREST,
            .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU = samplerInfo._addressMode,
            .addressModeV = samplerInfo._addressMode,
            .addressModeW = samplerInfo._addressMode,
            .mipLodBias = 0.0f,
            .compareEnable = false,
            .compareOp = VK_COMPARE_OP_NEVER,
            .minLod = 0.0f,
            .maxLod = samplerInfo._mipLevels,
            .borderColor = samplerInfo._borderColor,
            .unnormalizedCoordinates = false
        };
        if (samplerInfo._anisotropy && context.device().supportSamplerAnisotropy()) {
            createInfo.anisotropyEnable = VK_TRUE;
            createInfo.maxAnisotropy = MAX_ANISOTROPY;
        }

        util::vkCheck(vkCreateSampler(context.device().vkDevice(), &createInfo, nullptr, &this->_vkSampler), "Failed to create sampler");
    }

    CGemsVkSampler::~CGemsVkSampler() {
        if (this->_vkSampler != VK_NULL_HANDLE) {
            vkDestroySampler(this->_context.device().vkDevice(), this->_vkSampler, nullptr);
            this->_vkSampler = VK_NULL_HANDLE;
        }
    }

    void img_util::imageBarrier(const VkCommandBuffer commandBuffer, const VkImage image, const VkImageLayout oldLayout, const VkImageLayout newLayout, const VkPipelineStageFlags2 srcStageMask, const VkPipelineStageFlags2 dstStageMask, const VkAccessFlags2 srcAccessMask,
        const VkAccessFlags2 dstAccessMask, const uint32_t srcQueueFamilyIndex, uint32_t dstQueueFamilyIndex, const VkImageAspectFlags aspectMask) {
        const VkImageMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .srcStageMask = srcStageMask,
            .srcAccessMask = srcAccessMask,
            .dstStageMask = dstStageMask,
            .dstAccessMask = dstAccessMask,
            .oldLayout = oldLayout,
            .newLayout = newLayout,
            .srcQueueFamilyIndex = srcQueueFamilyIndex,
            .dstQueueFamilyIndex = dstQueueFamilyIndex,
            .image = image,
            .subresourceRange{
                .aspectMask = aspectMask,
                .baseMipLevel = 0,
                .levelCount = VK_REMAINING_MIP_LEVELS,
                .baseArrayLayer = 0,
                .layerCount = VK_REMAINING_ARRAY_LAYERS,
            },
        };

        const VkDependencyInfo dependencyInfo{
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &barrier,
        };

        vkCmdPipelineBarrier2(commandBuffer, &dependencyInfo);
    }

    void img_util::imageBarrier(const VkCommandBuffer commandBuffer, const VkImage image, const VkImageLayout oldLayout, const VkImageLayout newLayout, const VkPipelineStageFlags2 srcStageMask, const VkPipelineStageFlags2 dstStageMask,
                                const VkAccessFlags2 srcAccessMask, const VkAccessFlags2 dstAccessMask, const VkImageAspectFlags aspectMask) {
        imageBarrier(commandBuffer, image, oldLayout, newLayout, srcStageMask, dstStageMask, srcAccessMask, dstAccessMask, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, aspectMask);
    }
}
