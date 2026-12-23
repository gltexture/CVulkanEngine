//
// Created by ded on 10.12.2026.
//

#pragma once

#include <utility>
#include <vector>

#include "ECSComponent.h"
#include "CommonCore/Utility/Exceptions.h"

namespace cgems::ecs::storage {
    class IComponentStorage {
    public:
        virtual ~IComponentStorage() = default;

        [[nodiscard]] virtual std::size_t size() const noexcept = 0;
        [[nodiscard]] virtual std::size_t capacity() const noexcept = 0;

        virtual void validateReplacementFrom(IComponentStorage& source, std::size_t sourceIndex) = 0;
        virtual void replaceBackFrom(IComponentStorage& source, std::size_t sourceIndex) noexcept = 0;
        virtual void emplaceDefault() = 0;
        virtual void* emplaceDefaultAndGet() = 0;
        virtual void reserve(std::size_t capacity) = 0;
        virtual void moveAppendTo(IComponentStorage& destination, std::size_t index) = 0;
        virtual void eraseSwap(std::size_t index) noexcept = 0;
        [[nodiscard]] virtual std::size_t dataSize() const noexcept = 0;

        [[nodiscard]] virtual void* dataAt(std::size_t index) noexcept = 0;
        [[nodiscard]] virtual const void* dataAt(std::size_t index) const noexcept = 0;

        [[nodiscard]] virtual void* data() noexcept = 0;
        [[nodiscard]] virtual const void* data() const noexcept = 0;
    };

    template<registry::CGemsECSComponent T>
    class CGemsComponentStorage : public IComponentStorage {
    public:
        CGemsComponentStorage() = default;
        ~CGemsComponentStorage() override = default;

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsComponentStorage);

        void replaceBack(T&& component) noexcept {
            this->_data.back() = std::move(component);
        }

        void push(T&& data) {
            this->_data.emplace_back(std::move(data));
        }

        template<typename... Args>
        T& emplace(Args&&... args) {
            return this->_data.emplace_back(std::forward<Args>(args)...);
        }

        T& back() noexcept {
            return this->_data.back();
        }

        T& at(std::size_t index) noexcept {
            return this->_data[index];
        }

        const T& at(std::size_t index) const noexcept {
            return this->_data[index];
        }

        void* dataAt(std::size_t index) noexcept override {
            return &this->_data[index];
        }

        [[nodiscard]] const void* dataAt(std::size_t index) const noexcept override {
            return &this->_data[index];
        }

        void validateReplacementFrom(IComponentStorage& source, std::size_t sourceIndex) override;

        void replaceBackFrom(IComponentStorage& source, std::size_t sourceIndex) noexcept override;

        [[nodiscard]] std::size_t size() const noexcept override {
            return this->_data.size();
        }

        [[nodiscard]] std::size_t capacity() const noexcept override {
            return this->_data.capacity();
        }

        void emplaceDefault() override {
            this->_data.emplace_back();
        }

        void* emplaceDefaultAndGet() override {
            this->_data.emplace_back();
            return &this->_data.back();
        }

        void reserve(std::size_t capacity) override {
            this->_data.reserve(capacity);
        }

        void moveAppendTo(IComponentStorage& destination, std::size_t index) override;

        void eraseSwap(std::size_t index) noexcept override;

        [[nodiscard]] std::size_t dataSize() const noexcept override {
            return sizeof(T);
        }

        [[nodiscard]] void* data() noexcept override {
            return this->_data.data();
        }

        [[nodiscard]] const void* data() const noexcept override {
            return this->_data.data();
        }

    private:
        std::vector<T> _data;
    };
}

#include "ECSStorage.tpp"