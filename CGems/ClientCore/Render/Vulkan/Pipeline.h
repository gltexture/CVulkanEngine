//
// Created by ded on 16.09.2026.
//

#pragma once

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <span>

#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::shader {
    class CGemsVkShaderModule;
}

namespace cgems::client::render::vk {
    class CGemsVkDescriptorSetLayout;
    class CGemsVkContext;

    struct CGemsVkPushConstantRange;
}

namespace cgems::client::render::vk {
    using CRef_CGemsVkDescriptorSetLayout = const std::reference_wrapper<const CGemsVkDescriptorSetLayout>;
    using CRef_CGemsVkShaderModule = const std::reference_wrapper<const shader::CGemsVkShaderModule>;
    using CRef_CGemsVkPushConstantRange = const std::reference_wrapper<const CGemsVkPushConstantRange>;

    struct CGemsVkPushConstantRange {
        uint32_t _stage;
        uint32_t _offset;
        uint32_t _size;
    };

    class CGemsVkPipelineCache {
    public:
        explicit CGemsVkPipelineCache(const CGemsVkContext& context);

        ~CGemsVkPipelineCache();

        CLASS_NO_COPY(CGemsVkPipelineCache);

        [[nodiscard]] VkPipelineCache vkPipelineCache() const {
            return _vkPipelineCache;
        }

    private:
        const CGemsVkContext& _context;
        VkPipelineCache _vkPipelineCache{};
    };

    class CGemsVkPipelineBuildInfo {
    public:
        CGemsVkPipelineBuildInfo(
            std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
            std::span<const CRef_CGemsVkShaderModule> shaderModules,
            std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
            const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
            std::span<const VkFormat> vkColorFormats,
            VkFormat vkDepthFormat,
            bool useBlend
        );

        CGemsVkPipelineBuildInfo(
            std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
            std::span<const CRef_CGemsVkShaderModule> shaderModules,
            std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
            const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
            std::span<const VkFormat> vkColorFormats,
            bool useBlend
        );

        CGemsVkPipelineBuildInfo(
            std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
            std::span<const CRef_CGemsVkShaderModule> shaderModules,
            std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
            const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
            std::initializer_list<VkFormat> vkColorFormats,
            VkFormat vkDepthFormat,
            bool useBlend
        );

        CGemsVkPipelineBuildInfo(
            std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
            std::span<const CRef_CGemsVkShaderModule> shaderModules,
            std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
            const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
            std::initializer_list<VkFormat> vkColorFormats,
            bool useBlend
        );

        ~CGemsVkPipelineBuildInfo() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkPipelineBuildInfo);

        [[nodiscard]] std::span<const VkFormat> vkColorFormats() const {
            return _vkColorFormats;
        }

        [[nodiscard]] VkFormat vkDepthFormat() const {
            return _vkDepthFormat;
        }

        [[nodiscard]] std::span<CRef_CGemsVkPushConstantRange> pushConstantRanges() const {
            return _pushConstantRanges;
        }

        [[nodiscard]] std::span<CRef_CGemsVkShaderModule> shaderModules() const {
            return _shaderModules;
        }

        [[nodiscard]] std::span<CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts() const {
            return _descriptorSetLayouts;
        }

        [[nodiscard]] const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo() const {
            return _vkVertexInputInfo;
        }

        [[nodiscard]] bool isUseBlend() const {
            return _useBlend;
        }

    private:
        const std::span<const VkFormat> _vkColorFormats{};
        const VkFormat _vkDepthFormat{};
        const std::span<CRef_CGemsVkPushConstantRange> _pushConstantRanges;
        const std::span<CRef_CGemsVkShaderModule> _shaderModules;
        const std::span<CRef_CGemsVkDescriptorSetLayout> _descriptorSetLayouts;
        const VkPipelineVertexInputStateCreateInfo _vkVertexInputInfo{};
        const bool _useBlend;
    };

    class CGemsVkPipeline {
    public:
        CGemsVkPipeline(const CGemsVkContext& context, const CGemsVkPipelineBuildInfo& buildInfo);

        ~CGemsVkPipeline();

        CLASS_NO_COPY(CGemsVkPipeline);

        [[nodiscard]] VkPipeline vkPipeline() const {
            return _vkPipeline;
        }

        [[nodiscard]] VkPipelineLayout vkPipelineLayout() const {
            return _vkPipelineLayout;
        }

    protected:
        static void validateVertexInputState(const VkPipelineVertexInputStateCreateInfo& info);

    private:
        const CGemsVkContext& _context;
        VkPipeline _vkPipeline{};
        VkPipelineLayout _vkPipelineLayout{};
    };
}
