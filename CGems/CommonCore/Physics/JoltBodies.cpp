//
// Created by gltex on 20.11.2026.
//

#include "JoltBodies.h"
#include "JoltCore.h"

#include <limits>
#include <stdexcept>
#include <utility>

#include <glm/geometric.hpp>

#include <Jolt/Physics/Body/BodyInterface.h>

#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/TaperedCylinderShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/PlaneShape.h>
#include <Jolt/Geometry/Plane.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include "CommonCore/Utility/Debug.h"

namespace cgems::physics {
    CGemsPhysicsBody::CGemsPhysicsBody(CGemsPhysicsWorld& world, const std::string_view name, const JPH::BodyID bodyID)
        : _name{name}, _physicsWorld(world), _bodyID(bodyID) {
        log::debug("Created jolt object {}", name);
    }

    CGemsPhysicsBody::~CGemsPhysicsBody() {
        log::debug("Destroyed jolt object {}", this->_name);
    }

    glm::vec3 CGemsPhysicsBody::position() const {
        const JPH::BodyInterface& bodyInterface =this->_physicsWorld.bodyInterface();
        const JPH::RVec3 position = bodyInterface.GetPosition(this->_bodyID);
        return {
            (position.GetX()),
            (position.GetY()),
            (position.GetZ())
        };
    }

    glm::quat CGemsPhysicsBody::rotation() const {
        const JPH::BodyInterface& bodyInterface = this->_physicsWorld.bodyInterface();
        const JPH::Quat rotation = bodyInterface.GetRotation(this->_bodyID);
        return {rotation.GetW(), rotation.GetX(), rotation.GetY(), rotation.GetZ()};
    }

    void CGemsPhysicsBody::setPosition(const glm::vec3& position) const {
        this->_physicsWorld.bodyInterface().SetPosition(this->_bodyID, JPH::RVec3(position.x, position.y, position.z),
            JPH::EActivation::Activate
        );
    }

    void CGemsPhysicsBody::setRotation(const glm::quat& rotation) const {
        this->_physicsWorld.bodyInterface().SetRotation(this->_bodyID, JPH::Quat(rotation.x, rotation.y, rotation.z, rotation.w),
            JPH::EActivation::Activate
        );
    }

    void CGemsPhysicsBody::setLinearVelocity(const glm::vec3& velocity) const {
        this->_physicsWorld.bodyInterface().SetLinearVelocity(this->_bodyID,JPH::Vec3(velocity.x, velocity.y, velocity.z));
    }

    glm::vec3 CGemsPhysicsBody::linearVelocity() const {
        const JPH::Vec3 velocity = this->_physicsWorld.bodyInterface().GetLinearVelocity(this->_bodyID);
        return {velocity.GetX(), velocity.GetY(), velocity.GetZ()};
    }

    void CGemsPhysicsBody::setAngularVelocity(const glm::vec3& velocity) const {
        this->_physicsWorld.bodyInterface().SetAngularVelocity(this->_bodyID, JPH::Vec3(velocity.x, velocity.y, velocity.z));
    }

    glm::vec3 CGemsPhysicsBody::angularVelocity() const {
        const JPH::Vec3 velocity = this->_physicsWorld.bodyInterface().GetAngularVelocity(this->_bodyID);
        return {velocity.GetX(), velocity.GetY(), velocity.GetZ()};
    }

    void CGemsPhysicsBody::addForce(const glm::vec3& force) const {
        this->_physicsWorld.bodyInterface().AddForce(this->_bodyID, JPH::Vec3(force.x, force.y, force.z));
    }

    void CGemsPhysicsBody::addImpulse(const glm::vec3& impulse) const {
        this->_physicsWorld.bodyInterface().AddImpulse(this->_bodyID, JPH::Vec3(impulse.x, impulse.y, impulse.z));
    }

    void CGemsPhysicsBody::activate() const {
        this->_physicsWorld.bodyInterface().ActivateBody(this->_bodyID);
    }

    void CGemsPhysicsBody::deactivate() const {
        this->_physicsWorld.bodyInterface().DeactivateBody(this->_bodyID);
    }

    std::string CGemsPhysicsBody::toString() const {
        const auto pos = this->position();
        const auto rot = this->rotation();
        return fmt::format("Obj {}, pos: ({}, {}, {}), rot: ({}, {}, {}, {})",
            this->_name,
            pos.x, pos.y, pos.z,
            rot.w, rot.x, rot.y, rot.z
        );
    }

    CGemsPhysicsShape::CGemsPhysicsShape(JPH::RefConst<JPH::Shape> shape) :_shape(std::move(shape)) {
    }

    template<typename T>
    static CGemsPhysicsShape createShape(const T& settings) {
        auto result = settings.Create();
        if (result.HasError()) {
            throw exc::CGemsException(result.GetError().c_str());
        }
        return CGemsPhysicsShape(result.Get());
    }

    CGemsPhysicsShape util::createBox(const glm::vec3& halfExtent) {
        return CGemsPhysicsShape(new JPH::BoxShape(JPH::Vec3(
                    halfExtent.x,
                    halfExtent.y,
                    halfExtent.z
                )
            )
        );
    }

    CGemsPhysicsShape util::createSphere(const float radius) {
        return CGemsPhysicsShape(new JPH::SphereShape(radius));
    }

    CGemsPhysicsShape util::createCapsule(const float halfHeight, const float radius) {
        return CGemsPhysicsShape(new JPH::CapsuleShape(halfHeight, radius));
    }

    CGemsPhysicsShape util::createCylinder(const float halfHeight, const float radius) {
        return CGemsPhysicsShape(new JPH::CylinderShape(halfHeight, radius));
    }

    CGemsPhysicsShape util::createTaperedCapsule(const float halfHeight, const float topRadius, const float bottomRadius) {
        const JPH::TaperedCapsuleShapeSettings settings(
            halfHeight,
            topRadius,
            bottomRadius
        );
        return createShape(settings);
    }

    CGemsPhysicsShape util::createTaperedCylinder(const float halfHeight, const float topRadius, const float bottomRadius) {
        const JPH::TaperedCylinderShapeSettings settings(
            halfHeight,
            topRadius,
            bottomRadius
        );
        return createShape(settings);
    }

    CGemsPhysicsShape util::createConvexHull(const std::vector<glm::vec3>& points) {
        DEBUG::ASSERT(points.size() >= 4, "Convex hull requires at least 4 points");
        JPH::Array<JPH::Vec3> joltPoints;
        joltPoints.reserve(points.size());
        for (const glm::vec3& point : points) {
            joltPoints.emplace_back(
                point.x,
                point.y,
                point.z
            );
        }
        const JPH::ConvexHullShapeSettings settings(joltPoints);
        return createShape(settings);
    }

    CGemsPhysicsShape util::createMesh(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices) {
        DEBUG::ASSERT(!(vertices.empty() || indices.empty()), "Mesh requires vertices and indices");
        DEBUG::ASSERT(indices.size() % 3 == 0, "Mesh indices count must be divisible by 3");
        JPH::VertexList joltVertices;
        joltVertices.reserve(vertices.size());
        for (const glm::vec3& vertex : vertices) {
            joltVertices.emplace_back(
                vertex.x,
                vertex.y,
                vertex.z
            );
        }
        JPH::IndexedTriangleList joltTriangles;
        joltTriangles.reserve(indices.size() / 3);
        for (size_t i = 0; i < indices.size(); i += 3) {
            const uint32_t i0 = indices[i];
            const uint32_t i1 = indices[i + 1];
            const uint32_t i2 = indices[i + 2];
            DEBUG::ASSERT(!(i0 >= vertices.size() || i1 >= vertices.size() || i2 >= vertices.size()), "Plane normal cannot be zero");
            joltTriangles.emplace_back(i0, i1, i2, 0);
        }
        const JPH::MeshShapeSettings settings(std::move(joltVertices), std::move(joltTriangles));
        return createShape(settings);
    }

    CGemsPhysicsShape util::createPlane(const glm::vec3& normal, const float distance) {
        const float normalLength = glm::length(normal);
        DEBUG::ASSERT(normalLength >= std::numeric_limits<float>::epsilon(), "Plane normal cannot be zero");
        const glm::vec3 normalizedNormal = normal / normalLength;
        const JPH::Plane plane(JPH::Vec3(
                normalizedNormal.x,
                normalizedNormal.y,
                normalizedNormal.z
            ), distance
        );
        return CGemsPhysicsShape(new JPH::PlaneShape(plane));
    }

    JPH::BodyCreationSettings util::buildSettings(const JPH::Shape* shape, const CGemsPhysicsBodyCreationSettings& settings, const JPH::ObjectLayer objectLayer) {
        JPH::BodyCreationSettings bodySettings(shape, JPH::RVec3(
                settings.position.x,
                settings.position.y,
                settings.position.z
            ), JPH::Quat(
                settings.rotation.x,
                settings.rotation.y,
                settings.rotation.z,
                settings.rotation.w
            ),
            settings.motionType,
            objectLayer
        );

        bodySettings.mFriction = settings.friction;
        bodySettings.mRestitution = settings.restitution;
        bodySettings.mGravityFactor = settings.gravityFactor;
        bodySettings.mLinearDamping = settings.linearDamping;
        bodySettings.mAngularDamping = settings.angularDamping;

        bodySettings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
        bodySettings.mMassPropertiesOverride.mMass = settings.mass;

        return bodySettings;
    }
}
