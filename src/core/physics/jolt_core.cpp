//
// Created by ded on 20.11.2026.
//

#include "jolt_core.h"
#include <Jolt/Jolt.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/Memory.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

namespace cgems::physics::core {
    CGemsJoltSystem::CGemsJoltSystem() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();
    }

    CGemsJoltSystem::~CGemsJoltSystem() {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }

    JPH::uint CGemsBroadPhaseLayerInterface::GetNumBroadPhaseLayers() const {
        return layers::broad::NUM_LAYERS;
    }

    JPH::BroadPhaseLayer CGemsBroadPhaseLayerInterface::GetBroadPhaseLayer(const JPH::ObjectLayer layer) const {
        switch (layer) {
            case layers::object::NON_MOVING:
                return layers::broad::NON_MOVING;
            case layers::object::MOVING:
                return layers::broad::MOVING;
            default:
                return layers::broad::NON_MOVING;
        }
    }

    bool CGemsObjectVsBroadPhaseFilter::ShouldCollide(const JPH::ObjectLayer objectLayer, const JPH::BroadPhaseLayer broadPhaseLayer) const {
        if (objectLayer == layers::object::NON_MOVING) {
            return broadPhaseLayer == layers::broad::MOVING;
        }
        return true;
    }

    bool CGemsObjectLayerPairFilter::ShouldCollide(const JPH::ObjectLayer layer1, const JPH::ObjectLayer layer2) const {
        if (layer1 == layers::object::NON_MOVING) {
            return layer2 == layers::object::MOVING;
        }
        return true;
    }

    CGemsPhysicsWorld::CGemsPhysicsWorld()
        : _tempAllocator(10 * 1024 * 1024), _jobSystem(
              JPH::cMaxPhysicsJobs,
              JPH::cMaxPhysicsBarriers,
              static_cast<int>(std::max(1u, std::thread::hardware_concurrency() > 2u ? std::thread::hardware_concurrency() - 2u : 1u))
          )
    {
        this->_physicsSystem.Init(65536, 0, 65536, 10240, this->_broadPhaseLayerInterface, this->_objectVsBroadPhaseFilter, this->_objectLayerPairFilter);
        this->_physicsSystem.SetGravity(JPH::Vec3(0.0f, -9.81f, 0.0f));
    }

    body::CGemsPhysicsBody CGemsPhysicsWorld::createBody(const body::settings::CGemsPhysicsBodyCreationSettings& settings, const body::CGemsPhysicsShape& shape, JPH::EMotionType motionType) {
        const JPH::RefConst<JPH::Shape> shape1 = shape.shape();
        const JPH::ObjectLayer objectLayer = motionType == JPH::EMotionType::Static ? layers::object::NON_MOVING : layers::object::MOVING;
        const JPH::BodyCreationSettings settings1 = body::body_utils::buildSettings(shape1, settings, objectLayer);
        JPH::BodyInterface& bodyInterface = this->_physicsSystem.GetBodyInterface();
        const JPH::BodyID bodyId = bodyInterface.CreateAndAddBody(settings1, motionType == JPH::EMotionType::Static ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
        return body::CGemsPhysicsBody{*this, bodyId};
    }

    body::CGemsPhysicsBody CGemsPhysicsWorld::createBox(const glm::vec3& halfExtent, const glm::vec3& position, const JPH::EMotionType motionType) {
        const JPH::RefConst<JPH::Shape> _shape = body::body_utils::createBox(halfExtent).shape();
        const JPH::ObjectLayer objectLayer = motionType == JPH::EMotionType::Static ? layers::object::NON_MOVING : layers::object::MOVING;
        const JPH::BodyCreationSettings _settings(
            _shape, JPH::RVec3(position.x, position.y, position.z), JPH::Quat::sIdentity(), motionType, objectLayer
        );
        JPH::BodyInterface& bodyInterface = this->_physicsSystem.GetBodyInterface();
        const JPH::BodyID bodyId = bodyInterface.CreateAndAddBody(_settings, motionType == JPH::EMotionType::Static ? JPH::EActivation::DontActivate : JPH::EActivation::Activate);
        return body::CGemsPhysicsBody{*this, bodyId};
    }

    void CGemsPhysicsWorld::destroyBody(const JPH::BodyID bodyID) {
        JPH::BodyInterface& bodyInterface = this->_physicsSystem.GetBodyInterface();
        bodyInterface.RemoveBody(bodyID);
        bodyInterface.DestroyBody(bodyID);
    }

    void CGemsPhysicsWorld::update(const float deltaTime) {
        this->_physicsSystem.Update(deltaTime, 1, &this->_tempAllocator, &this->_jobSystem);
    }
}
