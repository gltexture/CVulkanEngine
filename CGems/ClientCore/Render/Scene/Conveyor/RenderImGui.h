//
// Created by gltex on 08.11.2026.
//

#pragma once

#include <array>
#include <atomic>
#include <memory>
#include <span>
#include <string_view>
#include <unordered_map>
#include <utility>

#include <imgui.h>
#include <vulkan/vulkan_core.h>

#include "ClientCore/Render/Vulkan/Buffers.h"
#include "ClientCore/Render/Vulkan/Config.hpp"
#include "CommonCore/Utility/IO.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client {
    namespace input {
        class CGemsInput;
    }

    struct CGemsRuntimeContext;
}

namespace cgems::client::cache {
    class CGemsClientCacheManager;
    class CGemsCacheCollection;
}

namespace cgems::client::asset {
    class CGemsAssetTexture2D;
}

namespace cgems::client::vk {
    class CGemsVkCommandPool;
    class CGemsVkQueue;
    class CGemsVkSampler;
    class CGemsVkPipeline;
    class CGemsVkDescriptorSetLayout;
    class CGemsVkDescriptorAllocator;
    class CGemsVkContext;
    class CGemsVkCommandBuffer;
    class CGemsVkAttachment2D;
}

namespace cgems::client::render {
    constexpr std::string_view DESC_ID_FONT_TEXTURE = "DESC_ID_FONT_TEXTURE";
    constexpr VkFormat IMGUI_COLOR_FORMAT {VK_FORMAT_R16G16B16A16_SFLOAT};

    struct ImGuiTexturePtr {
        VkDescriptorSet descriptorSet;
    };

    struct CGemsVkImGuiTextureData {
    private:
        inline static std::atomic_uint64_t _nextId{0};

    public:
        ImTextureID _id;
        io::CGemsResourcePath _texturePath;

        explicit CGemsVkImGuiTextureData(io::CGemsResourcePath texturePath) : _id(_nextId.fetch_add(1, std::memory_order_relaxed)), _texturePath(std::move(texturePath)) {}
    };

    class CGemsVkImGuiRenderer {
    public:
        CGemsVkImGuiRenderer(const vk::CGemsVkContext& context, const vk::CGemsVkQueue& graphicsQueue, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const vk::CGemsVkAttachment2D& dstAttachment, cache::CGemsClientCacheManager& cacheManager);
        ~CGemsVkImGuiRenderer();

        CLASS_NO_COPY_NO_MOVE(CGemsVkImGuiRenderer);

        void initCallbacks(input::CGemsInput& input);

        void renderImGui(const CGemsRuntimeContext& context, const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkAttachment2D& dstAttachment, uint32_t imageIndex);

        void onResize(const vk::CGemsVkAttachment2D& dstAttachment);

        void loadTextures(std::span<CGemsVkImGuiTextureData> textures);

    protected:
        void renderImGuiWindow(const CGemsRuntimeContext& context);

        void createRenderingData(const vk::CGemsVkAttachment2D& dstAttachment);
        void initImGui(const vk::CGemsVkQueue& graphicsQueue);
        void updateBuffers(uint32_t idx);

    private:
        const vk::CGemsVkContext& _context;
        vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
        cache::CGemsClientCacheManager& _cacheManager;
        VkRenderingAttachmentInfo _vkColorAttachmentInfo {};
        VkRenderingInfo _vkRenderingInfo {};
        std::array<std::unique_ptr<vk::CGemsVkBuffer>, config::MAX_FRAMES_IN_FLIGHT> _vtxBuffers{};
        std::array<std::unique_ptr<vk::CGemsVkBuffer>, config::MAX_FRAMES_IN_FLIGHT> _idxBuffers{};
        std::unique_ptr<vk::CGemsVkSampler> _fontTextureSampler {};
        std::unique_ptr<asset::CGemsAssetTexture2D> _fontTexture {};
        std::unique_ptr<vk::CGemsVkPipeline> _imguiPipeline {};
        std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _descriptorSetLayout_texture {};
        std::unordered_map<ImTextureID, VkDescriptorSet> _guiTextures;
        std::unique_ptr<ImGuiTexturePtr> _texturePtr {};
    };
}
