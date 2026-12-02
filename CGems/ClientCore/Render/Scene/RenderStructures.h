//
// Created by ded on 14.09.2026.
//

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <vulkan/vulkan_core.h>

#include "ClientCore/Render/Vulkan/Buffers.h"
#include "CommonCore/Utility/System.h"

namespace cgems::client::render::vk {
    class CGemsVkContext;
    class CGemsVkBuffer;
}

namespace cgems::client::render::structs {
    //struct CGemsRawMeshData {
    //    std::string id;
    //    std::vector<float> positions;
    //    std::vector<float> uv;
    //    std::vector<uint32_t> indices;
    //};

    struct CGemsMaterial {
        std::string _id;
        bool _hasTransparency;
    };

    class CGemsVkVertexBufferStruct {
    public:
        explicit CGemsVkVertexBufferStruct(const vk::CGemsVkContext& context) : _context{context} {
        }
        ~CGemsVkVertexBufferStruct();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkVertexBufferStruct);
        CGemsVkVertexBufferStruct(CGemsVkVertexBufferStruct&& other) noexcept :
        _context{other._context},
        _vkPipelineVertexInputStateCreateInfo{other._vkPipelineVertexInputStateCreateInfo},
        _vkVertexInputAttributeDescriptions{std::move(other._vkVertexInputAttributeDescriptions)},
        _vkVertexInputBindingDescriptions{std::move(other._vkVertexInputBindingDescriptions)} {
            _vkPipelineVertexInputStateCreateInfo.pVertexAttributeDescriptions = _vkVertexInputAttributeDescriptions.data();
            _vkPipelineVertexInputStateCreateInfo.pVertexBindingDescriptions =_vkVertexInputBindingDescriptions.data();
        }

        [[nodiscard]] const VkPipelineVertexInputStateCreateInfo& vkPipelineVertexInputStateCreateInfo() const {
            return _vkPipelineVertexInputStateCreateInfo;
        }

    protected:
        const vk::CGemsVkContext& _context;
        VkPipelineVertexInputStateCreateInfo _vkPipelineVertexInputStateCreateInfo{};
        std::vector<VkVertexInputAttributeDescription> _vkVertexInputAttributeDescriptions{};
        std::vector<VkVertexInputBindingDescription> _vkVertexInputBindingDescriptions{};
    };

    class CGemsVkMeshVertexBufferStruct : public CGemsVkVertexBufferStruct {
    public:
        static constexpr uint32_t NUMBER_OF_ATTRIBUTES = 2;
        static constexpr uint32_t POSITION_COMPONENTS = 3;
        static constexpr uint32_t UV_COMPONENTS = 2;

        explicit CGemsVkMeshVertexBufferStruct(const vk::CGemsVkContext& context);
        ~CGemsVkMeshVertexBufferStruct();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkMeshVertexBufferStruct);
        CGemsVkMeshVertexBufferStruct(CGemsVkMeshVertexBufferStruct&& other) noexcept = default;
    };

    class CGemsVkImGuiVertexBufferStruct : public CGemsVkVertexBufferStruct {
    public:
        static constexpr uint32_t NUMBER_OF_ATTRIBUTES = 3;
        static constexpr uint32_t VERTEX_SIZE = sizeof(float) * 5;

        explicit CGemsVkImGuiVertexBufferStruct(const vk::CGemsVkContext& context);
        ~CGemsVkImGuiVertexBufferStruct();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkImGuiVertexBufferStruct);
        CGemsVkImGuiVertexBufferStruct(CGemsVkImGuiVertexBufferStruct&& other) noexcept = default;
    };

    class CGemsMesh {
    public:
        CGemsMesh(std::string  id, vk::CGemsVkBuffer&& verticesBuffer, vk::CGemsVkBuffer&& indicesBuffer, const uint32_t& numIndices, std::string  materialId);

        ~CGemsMesh();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsMesh);

        CGemsMesh(CGemsMesh&& other) noexcept = default;

        [[nodiscard]] const std::string& id() const {
            return _id;
        }

        [[nodiscard]] const vk::CGemsVkBuffer& verticesBuffer() const {
            return _verticesBuffer;
        }

        [[nodiscard]] const vk::CGemsVkBuffer& indicesBuffer() const {
            return _indicesBuffer;
        }

        [[nodiscard]] uint32_t numIndices() const {
            return _numIndices;
        }

        [[nodiscard]] const std::string& materialId() const {
            return _materialId;
        }

    private:
        std::string _id;
        vk::CGemsVkBuffer _verticesBuffer;
        vk::CGemsVkBuffer _indicesBuffer;
        uint32_t _numIndices;
        std::string _materialId;
    };

    class CGemsModel {
    public:
        explicit CGemsModel(std::string  id);

        ~CGemsModel();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsModel);

        CGemsModel(CGemsModel&& other) noexcept = default;

        [[nodiscard]] const std::string& id() const {
            return _id;
        }

        [[nodiscard]] std::vector<CGemsMesh>& meshes() {
            return _meshes;
        }

        [[nodiscard]] const std::vector<CGemsMesh>& meshes() const {
            return _meshes;
        }

    private:
        std::string _id;
        std::vector<CGemsMesh> _meshes{};
    };
}
