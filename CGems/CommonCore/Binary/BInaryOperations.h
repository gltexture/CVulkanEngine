//
// Created by gltex on 21.12.2026.
//
#pragma once

#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <type_traits>
#include <vector>

#include "CommonCore/Utility/Exceptions.h"
#include "CommonCore/Utility/System.h"

namespace cgems::binary {
    class BinaryWriter {
    public:
        BinaryWriter() = default;
        ~BinaryWriter() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(BinaryWriter);

        template<typename T>
        requires std::is_trivially_copyable_v<T>
        void writeRaw(const T& value) {
            const auto bytes = std::as_bytes(std::span{&value, std::size_t{1}});
            this->_data.insert(this->_data.end(), bytes.begin(), bytes.end());
        }

        void writeBytes(const std::span<const std::byte> bytes) {
            this->_data.insert(this->_data.end(), bytes.begin(), bytes.end());
        }

        void writeUInt8(const std::uint8_t value) {
            this->writeIntegral(value);
        }

        void writeUInt16(const std::uint16_t value) {
            this->writeIntegral(value);
        }

        void writeUInt32(const std::uint32_t value) {
            this->writeIntegral(value);
        }

        void writeUInt64(const std::uint64_t value) {
            this->writeIntegral(value);
        }

        void writeInt8(const std::int8_t value) {
            this->writeIntegral(value);
        }

        void writeInt16(const std::int16_t value) {
            this->writeIntegral(value);
        }

        void writeInt32(const std::int32_t value) {
            this->writeIntegral(value);
        }

        void writeInt64(const std::int64_t value) {
            this->writeIntegral(value);
        }

        void writeFloat(const float value) {
            static_assert(std::numeric_limits<float>::is_iec559);
            static_assert(sizeof(float) == sizeof(std::uint32_t));
            this->writeIntegral(std::bit_cast<std::uint32_t>(value));
        }

        void writeDouble(const double value) {
            static_assert(std::numeric_limits<double>::is_iec559);
            static_assert(sizeof(double) == sizeof(std::uint64_t));
            this->writeIntegral(std::bit_cast<std::uint64_t>(value));
        }

        [[nodiscard]] std::size_t reserveUInt32() {
            const auto offset = this->getDataSize();
            this->writeUInt32(0);
            return offset;
        }

        void patchUInt32(const std::size_t offset, const std::uint32_t value) {
            if (const auto size = this->getDataSize(); offset > size || sizeof(value) > size - offset) {
                throw exc::CGemsException("Invalid UInt32 patch offset");
            }
            const auto encoded = toLittleEndian(value);
            std::memcpy(this->_data.data() + offset, &encoded, sizeof(encoded));
        }

        void truncate(const std::size_t size) {
            if (size > this->getDataSize()) {
                throw exc::CGemsException("Cannot extend buffer with truncate");
            }
            this->_data.resize(size);
        }

        [[nodiscard]] const std::vector<std::byte>& data() const noexcept {
            return this->getData();
        }

        [[nodiscard]] std::size_t dataSize() const noexcept {
            return this->getDataSize();
        }

        void clear() noexcept {
            this->_data.clear();
        }

        [[nodiscard]] const std::vector<std::byte>& getData() const noexcept {
            return this->_data;
        }

        [[nodiscard]] std::size_t getDataSize() const noexcept {
            return this->_data.size();
        }

    private:
        template<std::integral T>
        requires (!std::same_as<T, bool>)
        static constexpr T toLittleEndian(const T value) noexcept {
            static_assert(std::endian::native == std::endian::little || std::endian::native == std::endian::big);
            if constexpr (std::endian::native == std::endian::big) {
                return std::byteswap(value);
            }
            return value;
        }

        template<std::integral T>
        requires (!std::same_as<T, bool>)
        void writeIntegral(const T value) {
            this->writeRaw(toLittleEndian(value));
        }

        std::vector<std::byte> _data {};
    };

    class BinaryReader {
    public:
        explicit BinaryReader(const std::span<const std::byte> data) : _data(data) {};
        ~BinaryReader() = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(BinaryReader);

        template<typename T>
        requires std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>
        T readRaw() {
            const auto size = sizeof(T);
            if (this->_offset > this->_data.size() || size > this->_data.size() - this->_offset) {
                throw exc::CGemsException("Unexpected end of binary");
            }
            T value{};
            std::memcpy(&value, this->_data.data() + this->_offset, size);
            this->_offset += size;
            return value;
        }

        std::span<const std::byte> readBytes(const std::size_t size) {
            if (this->_offset > this->_data.size() || size > this->_data.size() - this->_offset) {
                throw exc::CGemsException("Unexpected end of binary");
            }
            const auto bytes = this->_data.subspan(this->_offset, size);
            this->_offset += size;
            return bytes;
        }

        std::vector<std::byte> readBytesCopy(const std::size_t size) {
            if (this->_offset > this->_data.size() || size > this->_data.size() - this->_offset) {
                throw exc::CGemsException("Unexpected end of binary");
            }
            const auto bytes = this->_data.subspan(this->_offset, size);
            std::vector result(bytes.begin(), bytes.end());
            this->_offset += size;
            return result;
        }

        std::uint8_t readUInt8() {
            return this->readIntegral<std::uint8_t>();
        }

        std::uint16_t readUInt16() {
            return this->readIntegral<std::uint16_t>();
        }

        std::uint32_t readUInt32() {
            return this->readIntegral<std::uint32_t>();
        }

        std::uint64_t readUInt64() {
            return this->readIntegral<std::uint64_t>();
        }

        std::int8_t readInt8() {
            return this->readIntegral<std::int8_t>();
        }

        std::int16_t readInt16() {
            return this->readIntegral<std::int16_t>();
        }

        std::int32_t readInt32() {
            return this->readIntegral<std::int32_t>();
        }

        std::int64_t readInt64() {
            return this->readIntegral<std::int64_t>();
        }

        float readFloat() {
            static_assert(std::numeric_limits<float>::is_iec559);
            static_assert(sizeof(float) == sizeof(std::uint32_t));
            return std::bit_cast<float>(this->readUInt32());
        }

        double readDouble() {
            static_assert(std::numeric_limits<double>::is_iec559);
            static_assert(sizeof(double) == sizeof(std::uint64_t));
            return std::bit_cast<double>(this->readUInt64());
        }

        void setPosition(const std::size_t pos) {
            if (pos > this->_data.size()) {
                throw exc::CGemsException("Unexpected end of binary data");
            }
            this->_offset = pos;
        }

        void rewind(const std::size_t size) {
            if (size > this->_offset) {
                throw exc::CGemsException("Cannot rewind before start of binary data");
            }
            this->_offset -= size;
        }

        void skip(const std::size_t size) {
            if (this->_offset > this->_data.size() || size > this->_data.size() - this->_offset) {
                throw exc::CGemsException("Unexpected end of binary data");
            }
            this->_offset += size;
        }

        [[nodiscard]] std::size_t getPosition() const noexcept {
            return this->_offset;
        }

        [[nodiscard]] std::size_t getRemainingSize() const noexcept {
            return this->_data.size() - this->_offset;
        }

        [[nodiscard]] bool isFinished() const noexcept {
            return this->_offset == this->_data.size();
        }

    private:
        template<std::integral T>
        requires (!std::same_as<T, bool>)
        T readIntegral() {
            static_assert(std::endian::native == std::endian::little || std::endian::native == std::endian::big, "Unsupported native endianness");
            T value {};
            const auto size = sizeof(T);
            if (this->_offset > this->_data.size() || size > this->_data.size() - this->_offset) {
                throw exc::CGemsException("Unexpected end of binary");
            }
            const auto* begin = this->_data.data() + this->_offset;
            std::memcpy(&value, begin, size);
            if constexpr (std::endian::native == std::endian::big) {
                value = std::byteswap(value);
            }
            this->_offset += size;
            return value;
        }

        const std::span<const std::byte> _data {};
        std::size_t _offset {0};
    };
}