/*
 * Created by gltex on 25.11.2026.
 */

#include "Entities.h"

#include <memory>
#include <string>
#include <utility>

#include "ClientAPI/Assets/Assets.h"
#include "ClientCore/render/Scene/SceneObjects.h"

#include "Entities_Impl.hpp"

namespace cgems::client::api::entities {
    CEntityTransform::CEntityTransform(std::unique_ptr<Impl> impl) : _impl{std::move(impl)} {}
    CEntityTransform::~CEntityTransform() = default;

    glm::vec3 CEntityTransform::position() const {
        return this->_impl->_transform._position;
    }

    glm::quat CEntityTransform::rotation() const {
        return this->_impl->_transform._rotation;
    }

    glm::vec3 CEntityTransform::scale() const {
        return this->_impl->_transform._scale;
    }

    void CEntityTransform::setPosition(const glm::vec3& position) const {
        this->_impl->_transform._position = position;
    }

    void CEntityTransform::setRotation(const glm::quat& rotation) const {
        this->_impl->_transform._rotation = rotation;
    }

    void CEntityTransform::setScale(const glm::vec3& scale) const {
        this->_impl->_transform._scale = scale;
    }

    glm::mat4 CEntityTransform::modelMatrix() const {
        return this->_impl->_transform.modelMatrix();
    }

    render::entity::CGemsEntityTransform& CSceneEntity::Impl::entityTransform() {
        return this->_entity.transform();
    }


    CSceneEntity::CSceneEntity(std::unique_ptr<Impl> impl) : _impl{std::move(impl)} {}

    CSceneEntity::~CSceneEntity() = default;

    std::string_view CSceneEntity::id() const noexcept {
        return this->_impl->_entity.id();
    }

    assets::ModelId CSceneEntity::modelId() const noexcept {
        return {this->_impl->_entity.modelId()};
    }

    const CEntityTransform& CSceneEntity::transform() const noexcept {
        return this->_impl->_transform;
    }

    CEntityTransform& CSceneEntity::transform() noexcept {
        return this->_impl->_transform;
    }

    CSceneEntitiesCollection::CSceneEntitiesCollection(std::unique_ptr<Impl> impl) : _impl{std::move(impl)} {}
    CSceneEntitiesCollection::~CSceneEntitiesCollection() = default;

    CSceneEntity CSceneEntitiesCollection::addEntity(const std::string_view id, const assets::ModelId& modelId) const {
        render::entity::CGemsSceneEntity entity{id, modelId.value};
        this->_impl->_entities.addEntity(std::move(entity));
        auto& storedEntity = this->_impl->_entities.entities().at(std::string{id});
        return CSceneEntity{std::make_unique<CSceneEntity::Impl>(storedEntity)};
    }

    bool CSceneEntitiesCollection::hasEntity(const std::string_view id) const {
        return this->_impl->_entities.hasEntity(id);
    }
}