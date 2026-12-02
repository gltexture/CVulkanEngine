//
// Created by ded on 01.12.2026.
//

#pragma once

#include <memory>

#include "ClientAPI/API.h"
#include "CommonCore/Utility/System.h"

DECLARE_BRIDGE_FORWARD_STRUCTURE

namespace cgems::client::api::camera {
    class CCamera {
    public:
        ~CCamera();

        CLASS_NO_COPY_NO_MOVEASSIGN(CCamera);
        CCamera(CCamera&&) noexcept = default;

        void moveForward(float distance) const;
        void moveBackwards(float distance) const;
        void moveLeft(float distance) const;
        void moveRight(float distance) const;
        void moveUp(float distance) const;
        void moveDown(float distance) const;

        void addRotation(float pitch, float yaw) const;

    private:
        DECLARE_BRIDGE
        PIMPL(CCamera)
        friend class CClientContext;
    };
}