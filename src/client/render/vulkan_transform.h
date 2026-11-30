//
// Created by ded on 24.09.2026.
//

#pragma once

#include <vulkan/vulkan_core.h>
#include "glm/glm.hpp"

namespace cgems::client::render::transform {
    class CGemsSceneProjection {
    public:
        CGemsSceneProjection(float fov, float zNear, float zFar, const VkExtent2D& extent);

        ~CGemsSceneProjection() = default;

        void resize(const VkExtent2D& extent);

        [[nodiscard]] glm::mat4 mat4Projection() const {
            return _projection;
        }

    private:
        glm::mat4 _projection{};
        float _fov;
        float _zNear;
        float _zFar;
    };
}
