//
// Created by ded on 12.10.2026.
//

#pragma once

#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include <vulkan/vulkan_core.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkDescriptorSet;
    class CGemsVkBuffer;
    class CGemsVkSampler;
    class CGemsVkImage2DView;
    class CGemsVkContext;
    class CGemsVkDescriptorsPool;
}

namespace cgems::client::render::vk {
    struct CGemsDescriptorTypeCount {
        VkDescriptorType _descType;
        uint32_t _descCount;
    };

    struct CGemsLayoutInfo {
        VkDescriptorType _descType;
        uint32_t _binding;
        uint32_t _descCount;
        VkShaderStageFlags _stage;
    };

    struct CGemsDescriptorSetInfo {
        std::vector<CGemsVkDescriptorSet> _descriptorSets;
        uint32_t _poolPos;
    };

    using CGemsImage2DView_CRef = std::reference_wrapper<const CGemsVkImage2DView>;

    class CGemsVkDescriptorsPool {
    public:
        CGemsVkDescriptorsPool(const CGemsVkContext& context, const std::vector<CGemsDescriptorTypeCount>& descriptorTypeCounts);

        ~CGemsVkDescriptorsPool();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkDescriptorsPool)

        CGemsVkDescriptorsPool(CGemsVkDescriptorsPool&& other) noexcept : _context(other._context), _descriptorTypeCounts(std::move(other._descriptorTypeCounts)), _vkDescriptorPool(other._vkDescriptorPool) {
            other._vkDescriptorPool = VK_NULL_HANDLE;
        };

        void freeDescriptorSet(const VkDescriptorSet& descriptorSet) const;

        [[nodiscard]] const std::vector<CGemsDescriptorTypeCount>& descriptorTypeCounts() const {
            return _descriptorTypeCounts;
        }

        [[nodiscard]] VkDescriptorPool vkDescriptorPool() const {
            return _vkDescriptorPool;
        }

    private:
        const CGemsVkContext& _context;
        std::vector<CGemsDescriptorTypeCount> _descriptorTypeCounts;
        VkDescriptorPool _vkDescriptorPool{};
    };


    struct CGemsVkDescriptorPoolInfo {
        std::unordered_map<VkDescriptorType, uint32_t> _descriptorCount;
        CGemsVkDescriptorsPool _descriptorsPool;
    };


    class CGemsVkDescriptorSetLayout {
    public:
        //CGemsDescriptorSetLayout(const CGemsContext& context, const std::initializer_list<CGemsLayoutInfo> layoutInfoArray)
        //    : CGemsDescriptorSetLayout(context, std::vector(layoutInfoArray.begin(), layoutInfoArray.end())) {}

        CGemsVkDescriptorSetLayout(const CGemsVkContext& context, const std::vector<CGemsLayoutInfo>&& layoutInfoArray);

        CGemsVkDescriptorSetLayout(const CGemsVkContext& context, CGemsLayoutInfo&& layoutInfo)
            : CGemsVkDescriptorSetLayout(context, std::vector{std::move(layoutInfo)}) {
        }

        ~CGemsVkDescriptorSetLayout();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkDescriptorSetLayout)

        CGemsVkDescriptorSetLayout(CGemsVkDescriptorSetLayout&& other) noexcept : _context(other._context), _layoutInfoArray(std::move(other._layoutInfoArray)), _vkDescriptorSetLayout(other._vkDescriptorSetLayout) {
            other._vkDescriptorSetLayout = VK_NULL_HANDLE;
        }

        [[nodiscard]] const CGemsLayoutInfo& layoutInfo() const {
            return _layoutInfoArray.at(0);
        }

        [[nodiscard]] const std::vector<CGemsLayoutInfo>& layoutInfoArray() const {
            return _layoutInfoArray;
        }

        [[nodiscard]] VkDescriptorSetLayout vkDescriptorSetLayout() const {
            return _vkDescriptorSetLayout;
        }

    private:
        const CGemsVkContext& _context;
        std::vector<CGemsLayoutInfo> _layoutInfoArray;
        VkDescriptorSetLayout _vkDescriptorSetLayout{};
    };

    class CGemsVkDescriptorSet {
    public:
        CGemsVkDescriptorSet(const CGemsVkContext& context, const CGemsVkDescriptorsPool& descriptorsPool, const CGemsVkDescriptorSetLayout& vkDescriptorSetLayout);

        ~CGemsVkDescriptorSet();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkDescriptorSet)

        CGemsVkDescriptorSet(CGemsVkDescriptorSet&& other) noexcept : _context(other._context), _descriptorsPool(other._descriptorsPool), _vkDescriptorSet(other._vkDescriptorSet) {
            other._vkDescriptorSet = VK_NULL_HANDLE;
        }

        void setBuffer(const CGemsVkBuffer& buffer, VkDeviceSize range, uint32_t binding, VkDescriptorType descriptorType) const;

        void setImage(const CGemsVkImage2DView& imageView, const CGemsVkSampler& sampler) const {
            this->setImage(imageView, sampler, 0);
        }

        void setImage(const CGemsVkImage2DView& imageView, const CGemsVkSampler& sampler, const uint32_t baseBinding) const {
            const std::array imageViews = {std::cref(imageView)};
            this->setImages(imageViews, sampler, baseBinding);
        }

        void setImages(std::span<const CGemsImage2DView_CRef> imageViews, const CGemsVkSampler& sampler, uint32_t baseBinding) const;

        void setImagesArray(std::span<const CGemsImage2DView_CRef> imageViews, const CGemsVkSampler& sampler, uint32_t baseBinding) const;

        [[nodiscard]] VkDescriptorSet vkDescriptorSet() const {
            return _vkDescriptorSet;
        }

    private:
        const CGemsVkContext& _context;
        const CGemsVkDescriptorsPool& _descriptorsPool;
        VkDescriptorSet _vkDescriptorSet{};
    };

    class CGemsVkDescriptorAllocator {
    public:
        explicit CGemsVkDescriptorAllocator(const CGemsVkContext& context);

        ~CGemsVkDescriptorAllocator();

        CLASS_NO_COPY_NO_MOVE(CGemsVkDescriptorAllocator)

        const std::vector<CGemsVkDescriptorSet>& allocateDescriptorSets(std::string_view id, uint32_t count, const CGemsVkDescriptorSetLayout& layout);

        const CGemsVkDescriptorSet& allocateDescriptorSet(const std::string_view id, const CGemsVkDescriptorSetLayout& layout) {
            return this->allocateDescriptorSets(id, 1, layout).front();
        }

        void freeDescriptorSet(std::string_view id);

        const CGemsVkDescriptorSet& getDescriptorSet(std::string_view id, uint32_t pos) const;

        [[nodiscard]] const std::unordered_map<VkDescriptorType, uint32_t>& vkDescriptorLimits() const {
            return _vkDescriptorLimits;
        }

        [[nodiscard]] const std::unordered_map<std::string, CGemsDescriptorSetInfo>& descriptorSetInfoMap() const {
            return _descriptorSetInfoMap;
        }

        [[nodiscard]] const std::vector<CGemsVkDescriptorPoolInfo>& descriptorPoolInfoList() const {
            return _descriptorPoolInfoList;
        }

    protected:
        void createDescriptorLimits();

        CGemsVkDescriptorPoolInfo createDescriptorPoolInfo();

    private:
        const CGemsVkContext& _context;
        std::unordered_map<VkDescriptorType, uint32_t> _vkDescriptorLimits{};
        std::unordered_map<std::string, CGemsDescriptorSetInfo> _descriptorSetInfoMap{};
        std::vector<CGemsVkDescriptorPoolInfo> _descriptorPoolInfoList{};
    };
}
