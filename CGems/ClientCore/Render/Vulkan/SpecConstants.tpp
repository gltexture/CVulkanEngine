//
// Created by ded on 04.11.2026.
//
#pragma once

#include "SpecConstants.h"
#include "CommonCore/Utility/Logging.h"

namespace cgems::client::render::vk {
    template<ValidSpecConst... Args>
    CGemsVkSpecConstants<Args...>::CGemsVkSpecConstants(Args... args) {
        uint32_t offset = 0;
        uint32_t i = 0;

        const auto entry = [&]<typename T0>(const T0& value) {
            using T = std::decay_t<T0>;

            using StorageType = SpecConstType<T>;
            StorageType convertedValue = static_cast<StorageType>(value);

            this->_entries[i] = {
                .constantID = i,
                .offset = offset,
                .size = sizeof(StorageType)
            };

            const auto* bytes = reinterpret_cast<const char*>(&convertedValue);
            this->_data.insert(this->_data.end(), bytes, bytes + sizeof(StorageType));

            offset += sizeof(StorageType);
            i++;
        };

        (entry(args), ...);

        this->_vkSpecializationInfo = {
            .mapEntryCount = static_cast<uint32_t>(this->_entries.size()),
            .pMapEntries = this->_entries.data(),
            .dataSize = this->_data.size(),
            .pData = this->_data.data()
        };
        log::debug("Created specialization constant");
    }

    template<ValidSpecConst ... Args>
    CGemsVkSpecConstants<Args...>::~CGemsVkSpecConstants() {
        log::debug("Destroyed specialization constant");
    }
}
