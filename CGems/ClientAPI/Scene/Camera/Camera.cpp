//
// Created by ded on 01.12.2026.
//

#include "Camera.h"

#include "Camera_Impl.hpp"
#include "ClientCore/Render/Scene/Camera/Camera.h"

namespace cgems::client::api::camera {
    CCamera::CCamera(std::unique_ptr<Impl> impl): _impl{std::move(impl)} {}
    CCamera::~CCamera() = default;

    void CCamera::moveForward(const float distance) const {
        _impl->_camera.moveForward(distance);
    }

    void CCamera::moveBackwards(const float distance) const {
        _impl->_camera.moveBackwards(distance);
    }

    void CCamera::moveLeft(const float distance) const {
        _impl->_camera.moveLeft(distance);
    }

    void CCamera::moveRight(const float distance) const {
        _impl->_camera.moveRight(distance);
    }

    void CCamera::moveUp(const float distance) const {
        _impl->_camera.moveUp(distance);
    }

    void CCamera::moveDown(const float distance) const {
        _impl->_camera.moveDown(distance);
    }

    void CCamera::addRotation(const float pitch, const float yaw) const {
        _impl->_camera.addRotation(pitch, yaw);
    }
}