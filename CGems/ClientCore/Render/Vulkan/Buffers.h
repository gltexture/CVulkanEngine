//
// Created by ded on 13.09.2026.
//

#pragma once

#include <cstdint>
#include <filesystem>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>

#include <vulkan/vulkan_core.h>
#include <vk_mem_alloc.h>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::asset::modelGen {
    struct CGemsAssetMeshData;
}

namespace cgems::client::render::vk {
    class CGemsVkContext;
    class CGemsVkCommandBuffer;
    class CGemsVkDescriptorAllocator;
    class CGemsVkDescriptorSetLayout;
}

namespace cgems::client::render::vk {
    class CGemsVkBuffer {
    public:
        CGemsVkBuffer(const CGemsVkContext& context, VkDeviceSize size, VkBufferUsageFlags bufferUsage, VmaMemoryUsage vmaMemoryUsage, VmaAllocationCreateFlags vmaFlags, VkMemoryPropertyFlags reqFlags);
        ~CGemsVkBuffer();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkBuffer);

        CGemsVkBuffer(CGemsVkBuffer&& other) noexcept
                : _context{other._context}, _vkBuffer{other._vkBuffer}, _vkRequestedSize{other._vkRequestedSize}, _vmaAllocation{other._vmaAllocation}, _mappedMemory{other._mappedMemory} {
            other._vkBuffer = VK_NULL_HANDLE;
            other._vmaAllocation = VK_NULL_HANDLE;
            other._mappedMemory = nullptr;
        }

        void* mapMem();

        void unMapMem();

        void flush() const;

        [[nodiscard]] VkDeviceAddress getBufferAddress() const;

        [[nodiscard]] VkBuffer vkBuffer() const {
            return _vkBuffer;
        }

        [[nodiscard]] const VkDeviceSize& vkRequestedSize() const {
            return _vkRequestedSize;
        }

        [[nodiscard]] const void* mappedMemory() const {
            return _mappedMemory;
        }

        [[nodiscard]] void* mappedMemory() {
            return _mappedMemory;
        }

    private:
        const CGemsVkContext& _context;
        VkDeviceAddress _vkDeviceAddress {0};
        VkBuffer _vkBuffer{};
        VkDeviceSize _vkRequestedSize{};
        VmaAllocation _vmaAllocation{};
        void* _mappedMemory{};
    };

    class CGemsVkBufferMapped {
    public:
        explicit CGemsVkBufferMapped(CGemsVkBuffer& buffer) : _buffer(buffer), _data(buffer.mapMem()) {
        }

        ~CGemsVkBufferMapped() {
            _buffer.unMapMem();
        }

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsVkBufferMapped)

        [[nodiscard]] void* data() const {
            return _data;
        }

    private:
        CGemsVkBuffer& _buffer;
        void* _data;
    };

    struct CGemsVkTransferBufferData {
        CGemsVkBuffer _src;
        CGemsVkBuffer _dst;

        void recordTransferCommand(const CGemsVkCommandBuffer& commandBuffer) const;
    };

    CGemsVkTransferBufferData createVerticesBuffer(const CGemsVkContext& context, const asset::modelGen::CGemsAssetMeshData& rawMeshData, const std::filesystem::path& vtxPath);

    CGemsVkTransferBufferData createIndicesBuffers(const CGemsVkContext& context, const asset::modelGen::CGemsAssetMeshData& rawMeshData, const std::filesystem::path& idxPath);

    namespace buff_util {
        CGemsVkBuffer allocateHostVisibleBuffer(const CGemsVkContext& context, CGemsVkDescriptorAllocator& allocator, VkDeviceSize size, VkBufferUsageFlags usage, std::string_view id, const CGemsVkDescriptorSetLayout& layout);

        std::vector<CGemsVkBuffer> allocateHostVisibleBuffers(const CGemsVkContext& context, CGemsVkDescriptorAllocator& allocator, VkDeviceSize size, VkBufferUsageFlags usage, uint32_t buffersCount, std::string_view id,
                                                              const CGemsVkDescriptorSetLayout& layout);

        inline VkPipelineVertexInputStateCreateInfo emptyVertexStruct() {
            return {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
                .vertexBindingDescriptionCount = 0,
                .vertexAttributeDescriptionCount = 0
              };
        };

        void copyMatrixToBuffer(CGemsVkBuffer& buffer, const glm::mat4& matrix, uint32_t offset);

        //VkDeviceAddress getBufferAddress(const CGemsContext& context, const CGemsBuffer& buffer);
    }
}
