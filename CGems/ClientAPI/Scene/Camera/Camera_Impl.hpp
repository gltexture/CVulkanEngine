//
// Created by ded on 01.12.2026.
//

#pragma once

#include "Camera.h"

namespace cgems::client::camera {
    class CGemsCamera;
}

namespace cgems::client::api::camera {
    struct CCamera::Impl {
        explicit Impl(client::camera::CGemsCamera& camera) : _camera{camera} {}
        client::camera::CGemsCamera& _camera;
    };
}