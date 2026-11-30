//
// Created by ded on 15.09.2026.
//

#pragma once

#include <string_view>

#include "core/utility/io.h"
#include "core/utility/system.h"
#include "Jolt/Compute/VK/ComputeShaderVK.h"

namespace cgems::client::render::vk {
    class CGemsVkContext;
}

namespace cgems::client::render::shader {
    class CGemsVkShaderModule {
    public:
        CGemsVkShaderModule(const vk::CGemsVkContext& context, const io::CGemsResourcePath& shaderSpvFileName, VkShaderStageFlagBits vkStage, const VkSpecializationInfo* vkSpecializationInfo);
        ~CGemsVkShaderModule();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkShaderModule);

        CGemsVkShaderModule(CGemsVkShaderModule&&) noexcept = default;

        [[nodiscard]] VkShaderModule vkShaderModule() const {
            return _vkShaderModule;
        }

        [[nodiscard]] const VkShaderStageFlagBits& vkStage() const {
            return _vkStage;
        }

        [[nodiscard]] const VkSpecializationInfo* vkSpecializationInfo() const {
            return _vkSpecializationInfo;
        }

    private:
        const vk::CGemsVkContext& _context;
        const VkShaderStageFlagBits _vkStage;
        const VkSpecializationInfo* _vkSpecializationInfo{};
        VkShaderModule _vkShaderModule{};
    };
}
