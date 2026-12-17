//
// Created by ded on 10.12.2026.
//

#pragma once

namespace cgems::ecs::storage {
    template<registry::ECSComponent T>
    void CGemsComponentStorage<T>::validateReplacementFrom(IComponentStorage& source, std::size_t sourceIndex) {
        CGemsComponentStorage* moveFrom = dynamic_cast<CGemsComponentStorage*>(&source);
        if (moveFrom == nullptr) {
            throw exc::CGemsException("Incompatible component storage type");
        }
        if (this->size() == 0) {
            throw exc::CGemsException("The component storage is empty");
        }
        if (sourceIndex >= source.size()) {
            throw exc::CGemsException("The component storage index for replacement is out of bounds: {}", sourceIndex);
        }
    }

    template<registry::ECSComponent T>
    void CGemsComponentStorage<T>::replaceBackFrom(IComponentStorage& source, std::size_t sourceIndex) noexcept {
        CGemsComponentStorage* moveFrom = dynamic_cast<CGemsComponentStorage*>(&source);
        if (moveFrom == nullptr) {
            return;
        }
        if (this->size() == 0) {
            return;
        }
        if (sourceIndex >= source.size()) {
            return;
        }
        this->_data.back() = std::move(moveFrom->_data[sourceIndex]);
    }

    template<registry::ECSComponent T>
    void CGemsComponentStorage<T>::moveAppendTo(IComponentStorage& destination, const std::size_t index) {
        if (index >= this->_data.size()) {
            return;
        }
        auto* storage = dynamic_cast<CGemsComponentStorage*>(&destination);
        if (storage == nullptr) {
            throw std::invalid_argument("Incompatible component storage type");
        }
        storage->push(std::move(this->_data[index]));
        this->eraseSwap(index);
    }

    template<registry::ECSComponent T>
    void CGemsComponentStorage<T>::eraseSwap(std::size_t index) noexcept {
        if (index >= this->_data.size()) {
            return;
        }
        if (index != this->_data.size() - 1) {
            this->_data[index] = std::move(this->_data.back());
        }
        this->_data.pop_back();
    }
}