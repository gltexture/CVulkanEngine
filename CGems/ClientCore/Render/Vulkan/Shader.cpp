//
// Created by ded on 15.09.2026.
//

#include "Shader.h"

#include <filesystem>
#include <fstream>
#include <vector>

#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/IO.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render::shader {
    CGemsVkShaderModule::CGemsVkShaderModule(const vk::CGemsVkContext& context, const io::CGemsResourcePath& shaderSpvFileName, const VkShaderStageFlagBits vkStage, const VkSpecializationInfo* vkSpecializationInfo)
        : _context{context}, _vkStage(vkStage), _vkSpecializationInfo(vkSpecializationInfo) {
        const std::filesystem::path spvFile = io::RS_RESOLVER / (io::CGemsResourcePath{io::SHADERS_COMPILED} / shaderSpvFileName);
        log::debug("Loading shader module: '{}'", spvFile.string());

        if (!std::filesystem::exists(spvFile)) {
            throw exc::CGemsException("Shader file does not exist: '{}'", spvFile.string());
        }
        if (!std::filesystem::is_regular_file(spvFile)) {
            throw exc::CGemsException("Shader path is not a regular file: '{}'", spvFile.string());
        }

        std::ifstream spv{spvFile, std::ios::binary | std::ios::ate};
        if (!spv) {
            throw exc::CGemsException("Failed to open shader file '{}'", spvFile.string());
        }

        const std::streamsize fileSize = spv.tellg();
        if (fileSize <= 0) {
            throw exc::CGemsException("Shader file is empty or its size could not be determined: '{}'", spvFile.string());
        }
        if (fileSize % sizeof(uint32_t) != 0) {
            throw exc::CGemsException("SPIR-V file '{}' has invalid size: {} bytes", spvFile.string(), fileSize);
        }

        spv.seekg(0, std::ios::beg);
        if (!spv) {
            throw exc::CGemsException("Failed to seek to the beginning of shader file '{}'", spvFile.string());
        }

        std::vector<char> spvFileContents(static_cast<size_t>(fileSize));
        spv.read(spvFileContents.data(), fileSize);
        if (spv.gcount() != fileSize || !spv) {
            throw exc::CGemsException("Failed to read shader file '{}': expected {} bytes, read {} bytes", spvFile.string(), fileSize, spv.gcount());
        }

        const auto* spvCode = reinterpret_cast<const uint32_t *>(spvFileContents.data());
        if (spvCode[0] != 0x07230203) {
            throw exc::CGemsException("Shader file '{}' has an invalid SPIR-V magic number", spvFile.string());
        }

        const VkShaderModuleCreateInfo spvModuleCreateInfo{
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = static_cast<size_t>(fileSize),
            .pCode = spvCode,
        };

        log::debug("Creating shader module: stage={}, size={} bytes", static_cast<uint32_t>(this->_vkStage), fileSize);
        vk::util::vkCheck(vkCreateShaderModule(this->_context.device().vkDevice(), &spvModuleCreateInfo, nullptr, &this->_vkShaderModule), "Failed to create shader module");
        log::debug("Shader module created successfully: '{}'", spvFile.string());
    }

    CGemsVkShaderModule::~CGemsVkShaderModule() {
        if (this->_vkShaderModule != VK_NULL_HANDLE) {
            vkDestroyShaderModule(this->_context.device().vkDevice(), this->_vkShaderModule, nullptr);
            this->_vkShaderModule = VK_NULL_HANDLE;
        }
    }
}
