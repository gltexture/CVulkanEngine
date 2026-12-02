//
// Created by ded on 04.11.2026.
//

#pragma once

#include <array>
#include <cstdint>
#include <type_traits>
#include <vector>

#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    template <typename T>
    using SpecConstType = std::conditional_t<
        std::is_same_v<std::decay_t<T>, bool>, uint32_t, std::decay_t<T>
    >;

    template<typename T>
    concept ValidSpecConst =
        std::is_same_v<T, int32_t> ||
        std::is_same_v<T, uint32_t> ||
        std::is_same_v<T, int64_t> ||
        std::is_same_v<T, uint64_t> ||
        std::is_same_v<T, float> ||
        std::is_same_v<T, double> ||
        std::is_same_v<T, bool>;

    template<ValidSpecConst... Args>
    class CGemsVkSpecConstants {
    public:
        explicit CGemsVkSpecConstants(Args... args);
        ~CGemsVkSpecConstants();

        CLASS_NO_COPY(CGemsVkSpecConstants)
        CGemsVkSpecConstants& operator=(CGemsVkSpecConstants&&) = default;
        CGemsVkSpecConstants(CGemsVkSpecConstants&& other) = default;

        [[nodiscard]] const VkSpecializationInfo& vkSpecializationInfo() const {
            return _vkSpecializationInfo;
        }

    private:
        std::vector<char> _data {};
        std::array<VkSpecializationMapEntry, sizeof...(Args)> _entries {};
        VkSpecializationInfo _vkSpecializationInfo{};
    };
}

#include "SpecConstants.tpp"
