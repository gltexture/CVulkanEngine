//
// Created by ded on 19.11.2026.
//

#pragma once

#include <memory>
#include <string_view>

namespace cgems::client::render {
    class CGemsMultipleRenderTargets;
}

namespace cgems::client::vk {
    class CGemsVkDescriptorAllocator;
    class CGemsVkContext;
    class CGemsVkSampler;
    class CGemsVkDescriptorSetLayout;
}

namespace cgems::client::debug {
    constexpr inline std::string_view DESC_ID_ALBEDO_TEXTURE_IMGUI = "DESC_ID_ALBEDO_TEXTURES";

    class CGemsImguiDebugWindowRenderer {
    public:
        CGemsImguiDebugWindowRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const render::CGemsMultipleRenderTargets& multipleRenderTargets);
        ~CGemsImguiDebugWindowRenderer();

        void renderDebugWindow();
        void onResize();

    private:
        const vk::CGemsVkContext& _context;
        vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
        const render::CGemsMultipleRenderTargets& _multipleRenderTargets;

        std::unique_ptr<vk::CGemsVkSampler> _textureSampler{};
        std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _textureLayout{};
    };

    inline std::unique_ptr<CGemsImguiDebugWindowRenderer> ImguiDebugWindowRenderer {};
    void createDebugImguiRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const render::CGemsMultipleRenderTargets& multipleRenderTargets);
    void destroyDebugImguiRenderer();
}
