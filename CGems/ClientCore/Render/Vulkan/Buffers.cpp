//
// Created by ded on 13.09.2026.
//

#include "Buffers.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "ClientCore/Render/Vulkan/Commands.h"
#include "ClientCore/Render/Vulkan/Descriptors.h"
#include "ClientCore/Render/Vulkan/MemoryAllocation.h"
#include "ClientCore/Render/Vulkan/RenderCore.h"
#include "ClientCore/Render/Assets/Models.h"

#include "CommonCore/Utility/Debug.h"
#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render::vk {
    CGemsVkBuffer::CGemsVkBuffer(const CGemsVkContext& context, const VkDeviceSize size, const VkBufferUsageFlags bufferUsage, const VmaMemoryUsage vmaMemoryUsage, const VmaAllocationCreateFlags vmaFlags, const VkMemoryPropertyFlags reqFlags) : _context{context} {
        this->_vkRequestedSize = size;
        const VkBufferCreateInfo bufferCreateInfo {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = size,
            .usage = bufferUsage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };

        const VmaAllocationCreateInfo memoryAllocateInfo {
            .flags = vmaFlags,
            .usage = vmaMemoryUsage,
            .requiredFlags = reqFlags
        };

        util::vkCheck(vmaCreateBuffer(this->_context.device().vkMemoryAllocator().vmaAllocator(), &bufferCreateInfo, &memoryAllocateInfo, &this->_vkBuffer, &this->_vmaAllocation, nullptr), "Failed to create buffer");
        if ((bufferUsage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT) > 0) {
            this->_vkDeviceAddress = this->getBufferAddress();
        }
    }

    CGemsVkBuffer::~CGemsVkBuffer() {
        if (this->_vkBuffer != VK_NULL_HANDLE) {
            vmaDestroyBuffer(this->_context.device().vkMemoryAllocator().vmaAllocator(), this->_vkBuffer, this->_vmaAllocation);
            this->_vkBuffer = VK_NULL_HANDLE;
            this->_vmaAllocation = VK_NULL_HANDLE;
        }
    }

    void* CGemsVkBuffer::mapMem() {
        if (this->_mappedMemory == nullptr) {
            util::vkCheck(vmaMapMemory(this->_context.device().vkMemoryAllocator().vmaAllocator(), this->_vmaAllocation, &this->_mappedMemory), "Failed to map buffer");
        }
        return this->_mappedMemory;
    }

    void CGemsVkBuffer::unMapMem() {
        if (this->_mappedMemory != nullptr) {
            vmaUnmapMemory(this->_context.device().vkMemoryAllocator().vmaAllocator(), this->_vmaAllocation);
            this->_mappedMemory = nullptr;
        }
    }

    void CGemsVkBuffer::flush() const {
        vmaFlushAllocation(this->_context.device().vkMemoryAllocator().vmaAllocator(), this->_vmaAllocation, 0, VK_WHOLE_SIZE);
    }

    VkDeviceAddress CGemsVkBuffer::getBufferAddress() const {
        const VkBufferDeviceAddressInfo bufferDeviceAddressInfo {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = this->vkBuffer()
        };
        const VkDeviceAddress address = vkGetBufferDeviceAddress(this->_context.device().vkDevice(), &bufferDeviceAddressInfo);
        DEBUG::ASSERT(address > 0, "Buffer was not created with VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT usage flag");
        return address;
    }

    void CGemsVkTransferBufferData::recordTransferCommand(const CGemsVkCommandBuffer& commandBuffer) const {
        const VkBufferCopy copyRegion{
            .srcOffset = 0,
            .dstOffset = 0,
            .size = this->_src.vkRequestedSize()
        };
        vkCmdCopyBuffer(commandBuffer.vkCommandBuffer(), this->_src.vkBuffer(), this->_dst.vkBuffer(), 1, &copyRegion);
    }

    CGemsVkTransferBufferData createVerticesBuffer(const CGemsVkContext& context, const asset::modelGen::CGemsAssetMeshData& rawMeshData, const std::filesystem::path& vtxPath) {
        const VkDeviceSize bufferSize = rawMeshData._vtxSize;
        const VkDeviceSize bufferOffset = rawMeshData._vtxOffset;

        log::debug("Creating vertex transfer buffers: file='{}', offset={} bytes, size={} bytes", vtxPath.string(), bufferOffset, bufferSize);

        DEBUG::ASSERT(bufferSize > 0, "Vertex buffer size is zero for file '{}'", vtxPath.string());
        DEBUG::ASSERT(bufferSize <= static_cast<VkDeviceSize>(std::numeric_limits<std::streamsize>::max()), "Vertex buffer size exceeds stream read limit: file='{}', size={} bytes", vtxPath.string(), bufferSize);
        DEBUG::ASSERT(bufferOffset <= static_cast<VkDeviceSize>(std::numeric_limits<std::streamoff>::max()), "Vertex buffer offset exceeds stream seek limit: file='{}', offset={} bytes", vtxPath.string(), bufferOffset);
        DEBUG::ASSERT(std::filesystem::is_regular_file(vtxPath), "Vertex file does not exist or is not a regular file: '{}'", vtxPath.string());

        const std::uintmax_t fileSize = std::filesystem::file_size(vtxPath);
        DEBUG::ASSERT(bufferOffset <= fileSize && bufferSize <= fileSize - bufferOffset, "Vertex data range exceeds file boundaries: file='{}', offset={} bytes, size={} bytes, file size={} bytes", vtxPath.string(), bufferOffset, bufferSize, fileSize);

        CGemsVkBuffer src{context, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
        CGemsVkBuffer dst{context, bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO, 0, 0};

        std::ifstream binFile{vtxPath, std::ios::binary | std::ios::in};
        DEBUG::ASSERT(binFile.is_open(), "Failed to open vertex file '{}'", vtxPath.string());

        log::debug("Mapping vertex staging buffer: size={} bytes", bufferSize);

        src.mapMem();
        void* mappedMemory = src.mappedMemory();
        DEBUG::ASSERT(mappedMemory != nullptr, "Failed to map vertex staging buffer: file='{}'", vtxPath.string());

        binFile.seekg(static_cast<std::streamoff>(bufferOffset), std::ios::beg);
        DEBUG::ASSERT(binFile.good(), "Failed to seek vertex file: file='{}', offset={} bytes", vtxPath.string(), bufferOffset);

        log::debug("Reading vertex data: file='{}', offset={} bytes, size={} bytes", vtxPath.string(), bufferOffset, bufferSize);

        binFile.read(static_cast<char*>(mappedMemory), static_cast<std::streamsize>(bufferSize));
        const std::streamsize bytesRead = binFile.gcount();

        src.unMapMem();

        DEBUG::ASSERT(bytesRead == static_cast<std::streamsize>(bufferSize), "Failed to read vertex data: file='{}', offset={} bytes, expected={} bytes, actual={} bytes", vtxPath.string(), bufferOffset, bufferSize, bytesRead);

        log::debug("Vertex staging buffer loaded successfully: file='{}', offset={} bytes, size={} bytes", vtxPath.string(), bufferOffset, bufferSize);

        return {std::move(src), std::move(dst)};
    }


    CGemsVkTransferBufferData createIndicesBuffers(const CGemsVkContext& context, const asset::modelGen::CGemsAssetMeshData& rawMeshData, const std::filesystem::path& idxPath) {
        const VkDeviceSize bufferSize = rawMeshData._idxSize;
        const VkDeviceSize bufferOffset = rawMeshData._idxOffset;

        log::debug("Creating index transfer buffers from '{}': offset={} bytes, size={} bytes", idxPath.string(), bufferOffset, bufferSize);

        DEBUG::ASSERT(bufferSize > 0, "Index buffer size is zero for file '{}'", idxPath.string());
        DEBUG::ASSERT(bufferSize <= static_cast<VkDeviceSize>(std::numeric_limits<std::streamsize>::max()), "Index buffer size exceeds stream read limit for file '{}': size={}", idxPath.string(), bufferSize);
        DEBUG::ASSERT(bufferOffset <= static_cast<VkDeviceSize>(std::numeric_limits<std::streamoff>::max()), "Index buffer offset exceeds stream seek limit for file '{}': offset={}", idxPath.string(), bufferOffset);
        DEBUG::ASSERT(std::filesystem::is_regular_file(idxPath), "Index file does not exist or is not a regular file: '{}'", idxPath.string());

        const std::uintmax_t fileSize = std::filesystem::file_size(idxPath);
        DEBUG::ASSERT(bufferOffset <= fileSize && bufferSize <= fileSize - bufferOffset, "Index file size mismatch for '{}': offset={} bytes, expected range={} bytes, actual file size={} bytes", idxPath.string(), bufferOffset, bufferSize, fileSize);

        CGemsVkBuffer src{context, bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
        CGemsVkBuffer dst{context, bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO, 0, 0};

        std::ifstream binFile{idxPath, std::ios::binary | std::ios::in};
        DEBUG::ASSERT(binFile.is_open(), "Failed to open index file '{}'", idxPath.string());

        log::debug("Mapping index staging buffer: size={} bytes", bufferSize);

        src.mapMem();
        void* mappedMemory = src.mappedMemory();
        DEBUG::ASSERT(mappedMemory != nullptr, "Failed to map index staging buffer for file '{}'", idxPath.string());

        binFile.seekg(static_cast<std::streamoff>(bufferOffset), std::ios::beg);
        DEBUG::ASSERT(binFile.good(), "Failed to seek index file '{}': offset={} bytes", idxPath.string(), bufferOffset);

        binFile.read(static_cast<char*>(mappedMemory), static_cast<std::streamsize>(bufferSize));
        const std::streamsize bytesRead = binFile.gcount();

        src.unMapMem();

        DEBUG::ASSERT(bytesRead == static_cast<std::streamsize>(bufferSize), "Failed to read index file '{}': offset={} bytes, expected={} bytes, read={} bytes", idxPath.string(), bufferOffset, bufferSize, bytesRead);

        log::debug("Index staging buffer loaded successfully: file='{}', offset={} bytes, size={} bytes", idxPath.string(), bufferOffset, bufferSize);

        return {std::move(src), std::move(dst)};
    }

    CGemsVkBuffer buff_util::allocateHostVisibleBuffer(const CGemsVkContext& context, CGemsVkDescriptorAllocator& allocator, const VkDeviceSize size, const VkBufferUsageFlags usage, const std::string_view id,
                                                      const CGemsVkDescriptorSetLayout& layout) {
        CGemsVkBuffer buffer{context, size, usage, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
        const auto& t = allocator.allocateDescriptorSets(std::string{id}, 1, layout).front();
        t.setBuffer(buffer, buffer.vkRequestedSize(), layout.layoutInfoArray().front()._binding, layout.layoutInfoArray().front()._descType);
        return buffer;
    }

    std::vector<CGemsVkBuffer> buff_util::allocateHostVisibleBuffers(const CGemsVkContext& context, CGemsVkDescriptorAllocator& allocator, const VkDeviceSize size, const VkBufferUsageFlags usage, const uint32_t buffersCount,
                                                                    const std::string_view id, const CGemsVkDescriptorSetLayout& layout) {
        std::vector<CGemsVkBuffer> buffers{};
        buffers.reserve(buffersCount);

        const auto& descriptorSets = allocator.allocateDescriptorSets(std::string{id}, buffersCount, layout);
        for (uint32_t i = 0; i < buffersCount; i++) {
            buffers.emplace_back(context, size, usage, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            descriptorSets[i].setBuffer(buffers.back(), buffers.back().vkRequestedSize(), layout.layoutInfoArray().front()._binding, layout.layoutInfoArray().front()._descType);
        }

        return buffers;
    }

    void buff_util::copyMatrixToBuffer(CGemsVkBuffer& buffer, const glm::mat4& matrix, const uint32_t offset) {
        buffer.mapMem();
        std::memcpy(static_cast<char *>(buffer.mappedMemory()) + offset, &matrix, sizeof(glm::mat4));
        buffer.unMapMem();
    }

    /*
    VkDeviceAddress buff_util::getBufferAddress(const CGemsContext& context, const CGemsBuffer& buffer) {
        const VkBufferDeviceAddressInfo bufferDeviceAddressInfo {
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = buffer.vkBuffer()
        };
        return vkGetBufferDeviceAddress(context.device().vkDevice(), &bufferDeviceAddressInfo);
    }
    */
}
