//
// Created by gltex on 25.11.2026.
//

#pragma once

#include <memory>
#include <string_view>

#include <glm/glm.hpp>

#include "ClientAPI/Assets/Assets.h"
#include "ClientAPI/API.h"

namespace cgems::client::api_bridge {
    class CGemsClientRuntimeAPIBridge;
}

DECLARE_BRIDGE_FS

namespace cgems::client::api::entities {
    class CEntityTransform {
    public:
        ~CEntityTransform();

        CLASS_NO_COPY_NO_MOVE(CEntityTransform);

        [[nodiscard]] glm::vec3 position() const;
        [[nodiscard]] glm::quat rotation() const;
        [[nodiscard]] glm::vec3 scale() const;

        void setPosition(const glm::vec3& position) const;
        void setRotation(const glm::quat& rotation) const;
        void setScale(const glm::vec3& scale) const;

        [[nodiscard]] glm::mat4 modelMatrix() const;

    private:
        friend class CSceneEntity;
        DECLARE_BRIDGE
        PIMPL(CEntityTransform)
    };


    class CSceneEntity {
    public:
        ~CSceneEntity();

        CLASS_NO_COPY_NO_MOVE(CSceneEntity);

        [[nodiscard]] std::string_view id() const noexcept;
        [[nodiscard]] assets::ModelId modelId() const noexcept;

        [[nodiscard]] const CEntityTransform& transform() const noexcept;
        [[nodiscard]] CEntityTransform& transform() noexcept;

    private:
        friend CSceneEntitiesCollection;
        DECLARE_BRIDGE
        PIMPL(CSceneEntity)
    };

    class CSceneEntitiesCollection {
    public:
        ~CSceneEntitiesCollection();

        CLASS_NO_COPY_NO_MOVE(CSceneEntitiesCollection);

        [[nodiscard]]
        CSceneEntity addEntity(std::string_view id, const assets::ModelId& modelId) const;

        [[nodiscard]]
        bool hasEntity(std::string_view id) const;

    private:
        DECLARE_BRIDGE
        PIMPL(CSceneEntitiesCollection)
    };
}
