//
// Created by ded on 01.12.2026.
//

#pragma once

#include "Camera.h"

namespace cgems::client::render::camera {
    class CGemsCamera;
}

namespace cgems::client::api::camera {
    struct CCamera::Impl {
        explicit Impl(render::camera::CGemsCamera& camera) : _camera{camera} {}
        render::camera::CGemsCamera& _camera;
    };
}