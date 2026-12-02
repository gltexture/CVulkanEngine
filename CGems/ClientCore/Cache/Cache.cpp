//
// Created by ded on 14.09.2026.
//

#include "ClientCore/Cache/Cache.h"

#include <cstring>
#include <ranges>
#include <utility>

#include <fmt/format.h>

#include "ClientCore/Render/Vulkan/Config.hpp"
#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Buffers.h"
#include "ClientCore/Render/Assets/Models.h"

#include "CommonCore/Utility/Debug.h"
#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/IO.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::cache {
    CGemsModelsCache::CGemsModelsCache(const render::vk::CGemsVkContext& context) : _context(context) {}

    CGemsModelsCache::~CGemsModelsCache() {
        log::debug("Cleaned up models cache");
    }

    void CGemsModelsCache::loadModels(const std::vector<render::asset::modelGen::CGemsAssetModelData>& models, const render::vk::CGemsVkCommandPool& commandPool, const render::vk::CGemsVkQueue& queue) {
        log::debug("Loading {} models into Vulkan", models.size());

        if (models.empty()) {
            log::debug("No models to load");
            return;
        }

        std::vector<render::vk::CGemsVkBuffer> stagingBuffers{}; // LIFECYCLE SAVE

        render::vk::CGemsVkCommandBuffer commandBuffer{this->_context, commandPool, true, true};
        log::debug("Beginning model transfer command recording");
        commandBuffer.beginRecording();

        uint64_t totalMeshes = 0;
        uint64_t totalStagingBytes = 0;

        for (const auto& [id, meshes, _materialsPath_Relative, _cachePath_Relative, _idxPath_Relative, _vtxPath_Relative]: models) {
            log::debug("Loading model '{}': meshes={}", id, meshes.size());

            const auto [modelIt, inserted] = this->_modelsMap.emplace(id, render::structs::CGemsModel{id});
            DEBUG::ASSERT(inserted, "Model '{}' is already loaded in Vulkan models cache", id);

            for (const auto& mesh: meshes) {
                log::debug("Loading mesh '{}' for model '{}': vertexSize={} bytes, indexSize={} bytes, materialId={}", mesh._id, id, mesh._vtxSize, mesh._idxSize, mesh._materialId);

                DEBUG::ASSERT(mesh._idxSize > 0 && mesh._idxSize % sizeof(uint32_t) == 0, "Invalid index buffer size for mesh '{}' in model '{}': size={} bytes, expected a non-zero multiple of {}", mesh._id, id, mesh._idxSize, sizeof(uint32_t));

                const auto verticesPath = io::RS_RESOLVER / _vtxPath_Relative;
                const auto indicesPath = io::RS_RESOLVER / _idxPath_Relative;

                render::vk::CGemsVkTransferBufferData verticesBuffers = render::vk::createVerticesBuffer(this->_context, mesh, verticesPath);
                render::vk::CGemsVkTransferBufferData indicesBuffer = render::vk::createIndicesBuffers(this->_context, mesh, indicesPath);

                verticesBuffers.recordTransferCommand(commandBuffer);
                indicesBuffer.recordTransferCommand(commandBuffer);

                stagingBuffers.emplace_back(std::move(verticesBuffers._src));
                stagingBuffers.emplace_back(std::move(indicesBuffer._src));

                totalStagingBytes += mesh._vtxSize + mesh._idxSize;
                ++totalMeshes;

                render::structs::CGemsMesh vulkanMesh{mesh._id, std::move(verticesBuffers._dst), std::move(indicesBuffer._dst), static_cast<uint32_t>(mesh._idxSize / sizeof(uint32_t)), mesh._materialId};
                modelIt->second.meshes().emplace_back(std::move(vulkanMesh));

                log::debug("Mesh '{}' loaded into transfer queue: indexCount={}, stagingBuffers={}", mesh._id, mesh._idxSize / sizeof(uint32_t), stagingBuffers.size());
            }
        }

        log::debug("Finished recording model transfers: models={}, meshes={}, stagingBuffers={}, stagingBytes={}", models.size(), totalMeshes, stagingBuffers.size(), totalStagingBytes);
        commandBuffer.endRecording();

        log::debug("Submitting model transfer commands and waiting for completion");
        commandBuffer.submitAndWait(queue);

        log::debug("Model loading completed: models={}, meshes={}, stagingBytes={}", models.size(), totalMeshes, totalStagingBytes);
    }

    const render::structs::CGemsModel* CGemsModelsCache::getModel(const std::string_view id) const {
        const auto it = this->_modelsMap.find(std::string{id});
        if (it == this->_modelsMap.end()) {
            return nullptr;
        }
        return &it->second;
    }

    CGemsTexturesCache::CGemsTexturesCache(const render::vk::CGemsVkContext& context) : _context(context) {
    }

    CGemsTexturesCache::~CGemsTexturesCache() {
        log::debug("Cleaned up textures cache");
    }

    void CGemsTexturesCache::transitTextures(const render::vk::CGemsVkCommandPool& commandPool, const render::vk::CGemsVkQueue& queue) {
        static std::uint64_t counter = 0;

        log::debug("Transitioning textures cache layouts");

        const auto numTextures = this->_indexedTexturesMap.map().size();
        log::debug("Texture cache contains {} textures, maximum={}", numTextures, renderConfig::MAX_TEXTURES_IN_CACHE);

        DEBUG::ASSERT(numTextures <= renderConfig::MAX_TEXTURES_IN_CACHE, "Texture cache exceeds maximum capacity: current={}, maximum={}", numTextures, renderConfig::MAX_TEXTURES_IN_CACHE);

        if (numTextures < renderConfig::MAX_TEXTURES_IN_CACHE) {
            const auto numDefaultTextures = renderConfig::MAX_TEXTURES_IN_CACHE - numTextures;
            log::debug("Creating {} default textures", numDefaultTextures);

            for (std::size_t i = 0; i < numDefaultTextures; i++) {
                const std::string id = fmt::format("default_texture_{}", counter++);
                log::debug("Creating default texture '{}'", id);
                this->loadTexture(id, io::RS_RESOLVER / io::CGemsResourcePath{io::ERROR_TEXTURE}, VK_FORMAT_R8G8B8A8_SRGB, true);
            }
        }

        log::debug("Recording texture layout transitions for {} textures", this->_indexedTexturesMap.map().size());

        const render::vk::CGemsVkCommandBuffer commandBuffer{this->_context, commandPool, true, true};
        commandBuffer.beginRecording();

        std::size_t transitionCount = 0;
        for (auto& v: this->_indexedTexturesMap.map() | std::views::values) {
            v.recordTextureTransition(commandBuffer);
            ++transitionCount;
        }

        log::debug("Recorded {} texture layout transitions", transitionCount);
        commandBuffer.endRecording();

        log::debug("Submitting texture layout transitions and waiting for completion");
        commandBuffer.submitAndWait(queue);

        log::debug("Destroying staging buffers for {} textures", transitionCount);
        for (auto& v: this->_indexedTexturesMap.map() | std::views::values) {
            v.destroyStgBuffer();
        }

        log::debug("Transitioned texture cache layouts: textures={}", transitionCount);
    }

    const render::asset::CGemsAssetTexture2D& CGemsTexturesCache::loadTexture(const std::string& id, const render::asset::CGemsAssetImageSrc& srcImage, const VkFormat& format) {
        if (const auto it = this->_indexedTexturesMap.map().find(id); it != this->_indexedTexturesMap.map().end()) {
            log::debug("Texture '{}' already exists in cache, reusing it", id);
            return it->second;
        }

        DEBUG::ASSERT(this->_indexedTexturesMap.map().size() < renderConfig::MAX_TEXTURES_IN_CACHE, "Texture cache is full: cannot load texture '{}', current={}, maximum={}", id, this->_indexedTexturesMap.map().size(), renderConfig::MAX_TEXTURES_IN_CACHE);

        log::debug("Loading texture '{}': format={}", id, static_cast<uint32_t>(format));

        auto texture = render::asset::CGemsAssetTexture2D{this->_context, id, srcImage, format};
        this->_indexedTexturesMap.emplace(id, std::move(texture));

        const auto it = this->_indexedTexturesMap.map().find(id);
        DEBUG::ASSERT(it != this->_indexedTexturesMap.map().end(), "Texture '{}' was not found in cache after insertion", id);

        log::debug("Texture '{}' loaded into cache: textures={}", id, this->_indexedTexturesMap.map().size());
        return it->second;
    }

    const render::asset::CGemsAssetTexture2D& CGemsTexturesCache::loadTexture(const std::string& id, const std::filesystem::path& texturePath, const VkFormat& format, const bool genMipMaps) {
        if (const auto it = this->_indexedTexturesMap.map().find(id); it != this->_indexedTexturesMap.map().end()) {
            log::debug("Texture '{}' already exists in cache, reusing it", id);
            return it->second;
        }

        log::debug("Loading texture '{}' from '{}': format={}", id, texturePath.string(), static_cast<uint32_t>(format));

        render::asset::CGemsAssetImageSrc srcImage = render::asset::imageLoad::loadImage(texturePath);
        srcImage._genMipMaps = genMipMaps;

        const render::asset::CGemsAssetTexture2D& texture = this->loadTexture(id, srcImage, format);
        return texture;
    }

    [[nodiscard]] int32_t CGemsTexturesCache::getPosition(const std::string& id) const {
        const auto res = this->_indexedTexturesMap.getIndexOf(id);
        if (res < 0) {
            log::debug("Texture '{}' was not found in cache", id);
            return -1;
        }

        log::trace("Texture '{}' found in cache at position {}", id, res);
        return res;
    }

    CGemsMaterialsCache::CGemsMaterialsCache(const render::vk::CGemsVkContext& context) : _context(context) {}

    CGemsMaterialsCache::~CGemsMaterialsCache() {
        log::debug("Cleaned up materials cache");
    }

    void CGemsMaterialsCache::loadMaterials(std::vector<render::asset::modelGen::CGemsAssetMaterialData>& materials, CGemsTexturesCache& texturesCache, const render::vk::CGemsVkCommandPool& commandPool, const render::vk::CGemsVkQueue& queue) {
        const std::size_t numMaterials = materials.size();
        log::debug("Loading {} materials into Vulkan", numMaterials);

        if (materials.empty()) {
            log::debug("No materials to load");
            return;
        }

        constexpr VkDeviceSize materialDataSize = sizeof(glm::vec4) + 4 * sizeof(int32_t);
        static_assert(MAT_BUFFER_SIZE == materialDataSize, "Material buffer size mismatch");

        const VkDeviceSize bufferSize = static_cast<VkDeviceSize>(MAT_BUFFER_SIZE) * numMaterials;
        log::debug("Allocating materials storage buffer: materials={}, bufferSize={} bytes, materialSize={} bytes", numMaterials, bufferSize, MAT_BUFFER_SIZE);

        render::vk::CGemsVkBuffer srcBuffer{this->_context, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO,
            VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
        render::vk::CGemsVkBuffer matBuffer{this->_context, bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO, 0, 0};

        const render::vk::CGemsVkCommandBuffer commandBuffer{this->_context, commandPool, true, true};
        commandBuffer.beginRecording();

        render::vk::CGemsVkTransferBufferData transferBufferData{
            ._src = std::move(srcBuffer),
            ._dst = std::move(matBuffer),
        };

        log::debug("Mapping materials staging buffer: size={} bytes", bufferSize);
        transferBufferData._src.mapMem();

        auto* mappedMemory = static_cast<char*>(transferBufferData._src.mappedMemory());
        DEBUG::ASSERT(mappedMemory != nullptr, "Failed to map materials staging buffer");

        VkDeviceSize offset = 0;
        std::size_t texturedMaterials = 0;

        for (std::size_t i = 0; i < numMaterials; i++) {
            auto& [_id, _texturePath, _diffuseColor, _hasTransparency] = materials.at(i);
            log::debug("Processing material '{}': index={}, texturePath='{}'", _id, i, _texturePath.path().string());

            if (offset + MAT_BUFFER_SIZE > bufferSize) {
                transferBufferData._src.unMapMem();

                DEBUG::ASSERT(false, "Materials buffer overflow while writing material '{}': offset={}, materialSize={}, bufferSize={}", _id, offset, MAT_BUFFER_SIZE, bufferSize);
            }

            int32_t texturePos = -1;
            int32_t hasTextureValue32 = 0;

            if (!_texturePath.isEmpty()) {
                const std::filesystem::path texturePath = io::RS_RESOLVER / _texturePath;

                if (std::filesystem::is_regular_file(texturePath)) {
                    const render::asset::CGemsAssetTexture2D& texture2D = texturesCache.loadTexture(texturePath.string(), texturePath, VK_FORMAT_R8G8B8A8_SRGB, true);
                    _hasTransparency = texture2D.hasTransparency();
                    texturePos = texturesCache.getPosition(texturePath.string());

                    if (texturePos < 0) {
                        transferBufferData._src.unMapMem();
                        DEBUG::ASSERT(false, "Texture '{}' was loaded but has no valid cache position for material '{}'", texturePath.string(), _id);
                    }

                    hasTextureValue32 = 1;
                    ++texturedMaterials;
                } else {
                    log::warn("Texture file does not exist for material '{}': '{}'. Material will use diffuse color only", _id, texturePath.string());
                }
            }

            if (hasTextureValue32 == 0) {
                _hasTransparency = _diffuseColor.w < 1.0f;
            }

            const render::structs::CGemsMaterial material{._id = _id, ._hasTransparency = _hasTransparency};

            if (this->_indexedMaterialsMap.map().contains(material._id)) {
                log::warn("Material '{}' already exists in cache and will be replaced", material._id);
            }

            this->_indexedMaterialsMap.emplace(material._id, material);

            std::memcpy(mappedMemory + offset, &_diffuseColor, sizeof(glm::vec4));
            offset += sizeof(glm::vec4);

            std::memcpy(mappedMemory + offset, &hasTextureValue32, sizeof(hasTextureValue32));
            offset += sizeof(hasTextureValue32);

            std::memcpy(mappedMemory + offset, &texturePos, sizeof(texturePos));
            offset += sizeof(texturePos);

            {
                constexpr int32_t padding = 0;
                std::memcpy(mappedMemory + offset, &padding, sizeof(padding));
                offset += sizeof(padding);

                std::memcpy(mappedMemory + offset, &padding, sizeof(padding));
                offset += sizeof(padding);
            }

            log::debug("Material '{}' serialized: textureEnabled={}, texturePosition={}, bytesWritten={}", _id, hasTextureValue32, texturePos, offset);
        }

        transferBufferData._src.unMapMem();

        DEBUG::ASSERT(offset == bufferSize, "Materials buffer size mismatch after serialization: expected={} bytes, written={} bytes", bufferSize, offset);

        log::debug("Materials serialized successfully: materials={}, texturedMaterials={}, bytesWritten={}", numMaterials, texturedMaterials, offset);

        transferBufferData.recordTransferCommand(commandBuffer);
        commandBuffer.endRecording();

        log::debug("Submitting materials buffer transfer and waiting for completion");
        commandBuffer.submitAndWait(queue);

        this->_materialsBuffer = std::make_unique<render::vk::CGemsVkBuffer>(std::move(transferBufferData._dst));
        log::debug("Materials storage buffer uploaded successfully: materials={}, size={} bytes", numMaterials, bufferSize);
    }

    const render::structs::CGemsMaterial* CGemsMaterialsCache::getMaterial(const std::string& id) const {
        const auto it = this->_indexedMaterialsMap.map().find(id);
        if (it == this->_indexedMaterialsMap.map().end()) {
            return nullptr;
        }
        return &it->second;
    }

    uint32_t CGemsMaterialsCache::getPosition(const std::string& id) const {
        const auto res = this->_indexedMaterialsMap.getIndexOf(id);
        if (res < 0) {
            throw exc::CGemsException("Material with id '{}' not found", id);
        }
        return static_cast<uint32_t>(res);
    }
}
