//
// Created by ded on 19.11.2026.
//

#pragma once

#include <memory>
#include <string_view>

namespace cgems::client::render::scene::mrt {
    class CGemsMultipleRenderTargets;
}

namespace cgems::client::render::vk {
    class CGemsVkDescriptorAllocator;
    class CGemsVkContext;
    class CGemsVkSampler;
    class CGemsVkDescriptorSetLayout;
}


namespace cgems::client::render::debug::imgui {
    constexpr inline std::string_view DESC_ID_ALBEDO_TEXTURE_IMGUI = "DESC_ID_ALBEDO_TEXTURES";

    class CGemsImguiDebugWindowRenderer {
    public:
        CGemsImguiDebugWindowRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const scene::mrt::CGemsMultipleRenderTargets& multipleRenderTargets);
        ~CGemsImguiDebugWindowRenderer();

        void renderDebugWindow();
        void onResize();

    private:
        const vk::CGemsVkContext& _context;
        vk::CGemsVkDescriptorAllocator& _descriptorAllocator;
        const scene::mrt::CGemsMultipleRenderTargets& _multipleRenderTargets;

        std::unique_ptr<vk::CGemsVkSampler> _textureSampler{};
        std::unique_ptr<vk::CGemsVkDescriptorSetLayout> _textureLayout{};
    };

    inline std::unique_ptr<CGemsImguiDebugWindowRenderer> ImguiDebugWindowRenderer {};
    void createDebugImguiRenderer(const vk::CGemsVkContext& context, vk::CGemsVkDescriptorAllocator& descriptorAllocator, const scene::mrt::CGemsMultipleRenderTargets& multipleRenderTargets);
    void destroyDebugImguiRenderer();
}
