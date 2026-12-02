//
// Created by ded on 16.11.2026.
//

#include "MultipleRenderTargets.h"

namespace cgems::client::render::scene::mrt {
    CGemsMultipleRenderTargets::CGemsMultipleRenderTargets(const vk::CGemsVkContext& context) : _context{context} {
        this->createPtrs();
    }

    void CGemsMultipleRenderTargets::reset() {
        this->_colorAlbedoAttachment.reset();
        this->_depthAttachment.reset();
        this->createPtrs();
    }

    void CGemsMultipleRenderTargets::createPtrs() {
        this->_colorAlbedoAttachment = vk::CGemsVkAttachment2D::createSimpleAttachment(this->_context, this->extent3D(), ALBEDO_FORMAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        this->_depthAttachment = vk::CGemsVkAttachment2D::createSimpleAttachment(this->_context, this->extent3D(), DEPTH_FORMAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
    }
}
