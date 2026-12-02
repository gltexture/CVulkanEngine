//
// Created by ded on 24.09.2026.
//

#pragma once

#include <map>
#include <string>
#include <string_view>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "CommonCore/Utility/System.h"

namespace cgems::client::render::entity {
    struct CGemsEntityTransform {
        glm::vec3 _position{0.0f, 0.0f, 0.0f};
        glm::quat _rotation{1.0f, 0.0f, 0.0f, 0.0f};
        glm::vec3 _scale{1.0f};

        [[nodiscard]] glm::mat4 modelMatrix() const {
            return glm::translate(glm::mat4{1.0f}, this->_position) * glm::mat4_cast(this->_rotation) * glm::scale(glm::mat4{1.0f}, this->_scale);
        }
    };

    class CGemsSceneEntity {
    public:
        CGemsSceneEntity(std::string_view id, std::string_view modelId);

        ~CGemsSceneEntity();

        CLASS_NO_COPY(CGemsSceneEntity);

        CGemsSceneEntity(CGemsSceneEntity&& other) = default;

        [[nodiscard]] const std::string& id() const {
            return _id;
        }

        [[nodiscard]] const std::string& modelId() const {
            return _modelId;
        }

        [[nodiscard]] const CGemsEntityTransform& transform() const {
            return _transform;
        }

        [[nodiscard]] CGemsEntityTransform& transform() {
            return _transform;
        }

    private:
        std::string _id;
        std::string _modelId;
        CGemsEntityTransform _transform;
    };

    class CGemsSceneEntitiesCollection {
    public:
        CGemsSceneEntitiesCollection();

        ~CGemsSceneEntitiesCollection() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsSceneEntitiesCollection);

        [[nodiscard]] std::map<std::string, CGemsSceneEntity>& entities() {
            return _entities;
        }

        [[nodiscard]] const std::map<std::string, CGemsSceneEntity>& entities() const {
            return _entities;
        }

        void addEntity(CGemsSceneEntity&& entity);

        [[nodiscard]] bool hasEntity(std::string_view id) const;

    private:
        std::map<std::string, CGemsSceneEntity> _entities;
    };
}
