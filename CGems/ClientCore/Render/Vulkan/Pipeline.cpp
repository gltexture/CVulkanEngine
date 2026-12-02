//
// Created by ded on 16.09.2026.
//

#include "Pipeline.h"

#include <array>
#include <cstdint>
#include <optional>
#include <ranges>
#include <vector>

#include "CommonCore/Utility/Logging.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/Shader.h"

namespace cgems::client::render::vk {
    CGemsVkPipelineCache::CGemsVkPipelineCache(const CGemsVkContext& context) : _context{context} {
        constexpr VkPipelineCacheCreateInfo pipelineCacheCreateInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO,
        };
        util::vkCheck(vkCreatePipelineCache(this->_context.device().vkDevice(), &pipelineCacheCreateInfo, nullptr, &this->_vkPipelineCache), "Error creating vkPipeline cache");
        log::info("Created Vulkan pipeline cache");
    }

    CGemsVkPipelineCache::~CGemsVkPipelineCache() {
        if (this->_vkPipelineCache != VK_NULL_HANDLE) {
            vkDestroyPipelineCache(this->_context.device().vkDevice(), this->_vkPipelineCache, nullptr);
            log::info("Destroyed Vulkan pipeline cache");
            this->_vkPipelineCache = VK_NULL_HANDLE;
        }
    }

    CGemsVkPipelineBuildInfo::CGemsVkPipelineBuildInfo(
        const std::span<CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
        const std::span<CRef_CGemsVkShaderModule> shaderModules,
        const std::span<CRef_CGemsVkPushConstantRange> pushConstantRanges,
        const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
        const std::span<const VkFormat> vkColorFormats, const VkFormat vkDepthFormat, const bool useBlend)
    : _vkColorFormats(vkColorFormats),
    _vkDepthFormat(vkDepthFormat),
    _pushConstantRanges(pushConstantRanges),
    _shaderModules(shaderModules),
    _descriptorSetLayouts(descriptorSetLayouts),
    _vkVertexInputInfo(vkVertexInputInfo),
    _useBlend(useBlend) {}

        CGemsVkPipelineBuildInfo::CGemsVkPipelineBuildInfo(
        const std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
        const std::span<const CRef_CGemsVkShaderModule> shaderModules,
        const std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
        const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
        const std::span<const VkFormat> vkColorFormats,
        const bool useBlend
    ) : CGemsVkPipelineBuildInfo(
        descriptorSetLayouts,
        shaderModules,
        pushConstantRanges,
        vkVertexInputInfo,
        vkColorFormats,
        VK_FORMAT_UNDEFINED,
        useBlend
    ) {}

    CGemsVkPipelineBuildInfo::CGemsVkPipelineBuildInfo(
        const std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
        const std::span<const CRef_CGemsVkShaderModule> shaderModules,
        const std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
        const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
        const std::initializer_list<VkFormat> vkColorFormats,
        const VkFormat vkDepthFormat,
        const bool useBlend
    ) : CGemsVkPipelineBuildInfo(
        descriptorSetLayouts,
        shaderModules,
        pushConstantRanges,
        vkVertexInputInfo,
        std::span{vkColorFormats.begin(), vkColorFormats.size()},
        vkDepthFormat,
        useBlend
    ) {}

    CGemsVkPipelineBuildInfo::CGemsVkPipelineBuildInfo(
        const std::span<const CRef_CGemsVkDescriptorSetLayout> descriptorSetLayouts,
        const std::span<const CRef_CGemsVkShaderModule> shaderModules,
        const std::span<const CRef_CGemsVkPushConstantRange> pushConstantRanges,
        const VkPipelineVertexInputStateCreateInfo& vkVertexInputInfo,
        const std::initializer_list<VkFormat> vkColorFormats,
        const bool useBlend
    ) : CGemsVkPipelineBuildInfo(
        descriptorSetLayouts,
        shaderModules,
        pushConstantRanges,
        vkVertexInputInfo,
        std::span{vkColorFormats.begin(), vkColorFormats.size()},
        VK_FORMAT_UNDEFINED,
        useBlend
    ) {}

    void CGemsVkPipeline::validateVertexInputState(const VkPipelineVertexInputStateCreateInfo& info) {
        if (info.sType != VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO) {
            throw exc::CGemsException("Invalid VkPipelineVertexInputStateCreateInfo::sType");
        }

        if (info.vertexBindingDescriptionCount > 0 && info.pVertexBindingDescriptions == nullptr) {
            throw exc::CGemsException("Vertex binding descriptions pointer is null");
        }

        if (info.vertexAttributeDescriptionCount > 0 && info.pVertexAttributeDescriptions == nullptr) {
            throw exc::CGemsException("Vertex attribute descriptions pointer is null");
        }

       //if (info.vertexBindingDescriptionCount == 0) {
       //    throw exc::CGemsException("No vertex binding descriptions provided");
       //}

       //if (info.vertexAttributeDescriptionCount == 0) {
       //    throw exc::CGemsException("No vertex attribute descriptions provided");
       //}

        for (uint32_t i = 0; i < info.vertexAttributeDescriptionCount; ++i) {
            const auto& [location, binding, format, offset] = info.pVertexAttributeDescriptions[i];
            if (format == VK_FORMAT_UNDEFINED) {
                throw exc::CGemsException("Vertex attribute has undefined format");
            }
            log::debug("Vertex attribute: location={}, binding={}, format={}, offset={}", location, binding,static_cast<int>(format), offset);
        }

        for (uint32_t i = 0; i < info.vertexBindingDescriptionCount; ++i) {
            const auto& [binding, stride, inputRate] = info.pVertexBindingDescriptions[i];
            if (stride == 0) {
                throw exc::CGemsException("Vertex binding has zero stride");
            }
            log::debug("Vertex binding: binding={}, stride={}, inputRate={}", binding, stride, static_cast<int>(inputRate));
        }
    }

    CGemsVkPipeline::CGemsVkPipeline(const CGemsVkContext& context, const CGemsVkPipelineBuildInfo& buildInfo) : _context{context} {
        std::vector<VkPipelineShaderStageCreateInfo> shaderStages{};
        shaderStages.reserve(buildInfo.shaderModules().size());
        validateVertexInputState(buildInfo.vkVertexInputInfo());
        for (const auto& t: buildInfo.shaderModules()) {
            VkPipelineShaderStageCreateInfo shaderStageCreateInfo{
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .stage = t.get().vkStage(),
                .module = t.get().vkShaderModule(),
                .pName = "main"
            };
            if (t.get().vkSpecializationInfo() != nullptr) {
                shaderStageCreateInfo.pSpecializationInfo = t.get().vkSpecializationInfo();
            }
            shaderStages.emplace_back(shaderStageCreateInfo);
        }
        const VkPipelineInputAssemblyStateCreateInfo inputAssemblyState{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST
        };
        const VkPipelineViewportStateCreateInfo viewportState{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .viewportCount = 1,
            .scissorCount = 1
        };
        const VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .polygonMode = VK_POLYGON_MODE_FILL,
            .cullMode = VK_CULL_MODE_NONE, //VK_CULL_MODE_BACK_BIT
            .frontFace = VK_FRONT_FACE_CLOCKWISE,
            .lineWidth = 1.0F
        };
        const VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
        };
        constexpr std::array dynamicStates{
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };
        const VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
            .pDynamicStates = dynamicStates.data()
        };
        VkPipelineColorBlendAttachmentState blendAttachmentState{
            .blendEnable = buildInfo.isUseBlend() ? VK_TRUE : VK_FALSE,
            .colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT |
            VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT |
            VK_COLOR_COMPONENT_A_BIT
        };
        if (buildInfo.isUseBlend()) {
            blendAttachmentState.colorBlendOp = VK_BLEND_OP_ADD;
            blendAttachmentState.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
            blendAttachmentState.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            blendAttachmentState.alphaBlendOp = VK_BLEND_OP_ADD;
            blendAttachmentState.srcAlphaBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
            blendAttachmentState.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        }
        const VkPipelineColorBlendStateCreateInfo colorBlendState{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = 1,
            .pAttachments = &blendAttachmentState
        };
        const VkFormat depthFormat = buildInfo.vkDepthFormat();
        std::optional<VkPipelineDepthStencilStateCreateInfo> depthStencilStateCreateInfoOptional{};
        if (buildInfo.vkDepthFormat() != VK_FORMAT_UNDEFINED) {
            constexpr VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo{
                .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
                .depthTestEnable = VK_TRUE,
                .depthWriteEnable = VK_TRUE,
                .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
                .depthBoundsTestEnable = VK_FALSE,
                .stencilTestEnable = VK_FALSE,
            };
            depthStencilStateCreateInfoOptional.emplace(depthStencilStateCreateInfo);
        }
        VkPipelineRenderingCreateInfo renderingCreateInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount = static_cast<uint32_t>(buildInfo.vkColorFormats().size()),
            .pColorAttachmentFormats = buildInfo.vkColorFormats().data(),
            .depthAttachmentFormat = depthFormat
        };

        std::vector<VkPushConstantRange> pushConstantRanges{};
        pushConstantRanges.reserve(buildInfo.pushConstantRanges().size());
        for (const auto& t: buildInfo.pushConstantRanges()) {
            const VkPushConstantRange pushConstantRange{
                .stageFlags = t.get()._stage,
                .offset = t.get()._offset,
                .size = t.get()._size
            };
            pushConstantRanges.push_back(pushConstantRange);
        }

        const auto layouts = buildInfo.descriptorSetLayouts() | std::views::transform([](const auto& t) {
            return t.get().vkDescriptorSetLayout();
        });
        const std::vector descriptorSetLayouts(layouts.begin(), layouts.end());

        const VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size()),
            .pSetLayouts = descriptorSetLayouts.data(),
            .pushConstantRangeCount = static_cast<uint32_t>(pushConstantRanges.size()),
            .pPushConstantRanges = pushConstantRanges.data()
        };


        util::vkCheck(vkCreatePipelineLayout(this->_context.device().vkDevice(), &pipelineLayoutCreateInfo, nullptr, &this->_vkPipelineLayout), "Failed to create pipeline layout");
        VkGraphicsPipelineCreateInfo createInfo{
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext = &renderingCreateInfo,
            .stageCount = static_cast<uint32_t>(shaderStages.size()),
            .pStages = shaderStages.data(),
            .pVertexInputState = &buildInfo.vkVertexInputInfo(),
            .pInputAssemblyState = &inputAssemblyState,
            .pViewportState = &viewportState,
            .pRasterizationState = &rasterizationStateCreateInfo,
            .pMultisampleState = &multisampleStateCreateInfo,
            .pColorBlendState = &colorBlendState,
            .pDynamicState = &dynamicStateCreateInfo,
            .layout = this->_vkPipelineLayout,
            .renderPass = VK_NULL_HANDLE
        };
        if (depthStencilStateCreateInfoOptional.has_value()) {
            createInfo.pDepthStencilState = &depthStencilStateCreateInfoOptional.value();
        }
        util::vkCheck(vkCreateGraphicsPipelines(this->_context.device().vkDevice(), this->_context.pipelineCache().vkPipelineCache(), 1, &createInfo, nullptr, &this->_vkPipeline), "Error creating graphics pipeline");
    }

    CGemsVkPipeline::~CGemsVkPipeline() {
        if (this->_vkPipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(this->_context.device().vkDevice(), this->_vkPipelineLayout, nullptr);
        }
        if (this->_vkPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(this->_context.device().vkDevice(), this->_vkPipeline, nullptr);
        }
    }
}
