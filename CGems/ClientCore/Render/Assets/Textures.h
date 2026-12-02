//
// Created by ded on 08.10.2026.
//

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

#include <vulkan/vulkan_core.h>
#include <glm/vec2.hpp>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkCommandBuffer;
    class CGemsVkContext;
    class CGemsVkBuffer;
    class CGemsVkImage2DView;
    class CGemsVkImage2D;
}

namespace cgems::client::render::asset {
    struct CGemsAssetImageSrc {
        ~CGemsAssetImageSrc();

        CGemsAssetImageSrc(unsigned char* data, const size_t dataSize, const glm::ivec2 size, const uint32_t channels)
            : _data(data), _dataSize(dataSize), _size(size), _channels(channels) {
        }

        CLASS_NO_COPY(CGemsAssetImageSrc);

        bool _genMipMaps{true};
        bool _dataHandle{true};
        unsigned char* _data;
        size_t _dataSize;
        glm::ivec2 _size;
        uint32_t _channels;
    };

    class CGemsAssetTexture2D {
    public:
        CGemsAssetTexture2D(const vk::CGemsVkContext& context, std::string id, const CGemsAssetImageSrc& imageSrc, const VkFormat& format);

        ~CGemsAssetTexture2D();

        CLASS_NO_COPY(CGemsAssetTexture2D);

        CGemsAssetTexture2D(CGemsAssetTexture2D&& other) noexcept;

        CGemsAssetTexture2D& operator=(CGemsAssetTexture2D&& other) noexcept;

        void recordTextureTransition(const vk::CGemsVkCommandBuffer& commandBuffer);

        void recordCopyBuffer(const vk::CGemsVkCommandBuffer& commandBuffer, const vk::CGemsVkBuffer& bufferData) const;

        void destroyStgBuffer();

        [[nodiscard]] const std::string& id() const {
            return _id;
        }

        [[nodiscard]] const glm::vec2& size() const {
            return _size;
        }

        [[nodiscard]] bool recordedTransitionFlag() const {
            return _recordedTransition;
        }

        [[nodiscard]] const vk::CGemsVkImage2D& image() const {
            return *_image;
        }

        [[nodiscard]] const vk::CGemsVkImage2DView& imageView() const {
            return *_imageView;
        }

        [[nodiscard]] const vk::CGemsVkBuffer* stgBuffer() const {
            return _stgBuffer.get();
        }

        [[nodiscard]] bool hasTransparency() const {
            return _hasTransparency;
        }

    protected:
        void createStgBuffer(const vk::CGemsVkContext& context, const unsigned char* _data, const size_t& _dataSize);

        void transparencyCheck(const CGemsAssetImageSrc& imageSrc);

        void recordMipMapGeneration(const vk::CGemsVkCommandBuffer& commandBuffer) const;

    private:
        std::string _id;
        glm::vec2 _size;
        bool _recordedTransition{false};
        std::unique_ptr<vk::CGemsVkImage2D> _image;
        std::unique_ptr<vk::CGemsVkImage2DView> _imageView;
        std::unique_ptr<vk::CGemsVkBuffer> _stgBuffer;
        bool _genMipMaps{true};
        bool _hasTransparency{false};
    };
    
    namespace imageLoad {
        CGemsAssetImageSrc loadImage(const std::filesystem::path& imagePath);
    }
}
