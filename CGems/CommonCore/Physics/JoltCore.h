//
// Created by ded on 20.11.2026.
//

#pragma once

#include <glm/vec3.hpp>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>

#include "CommonCore/Utility/System.h"
#include "JoltBodies.h"

namespace cgems::physics::core {
    namespace layers {
        namespace object {
            static constexpr JPH::ObjectLayer NON_MOVING = 0;
            static constexpr JPH::ObjectLayer MOVING = 1;
            static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
        }
        namespace broad {
            static constexpr JPH::BroadPhaseLayer NON_MOVING{0};
            static constexpr JPH::BroadPhaseLayer MOVING{1};
            static constexpr JPH::uint NUM_LAYERS = 2;
        }
    }

    class CGemsJoltSystem {
    public:
        CGemsJoltSystem();
        ~CGemsJoltSystem();

        CLASS_NO_COPY_NO_MOVE(CGemsJoltSystem);
    };

    class CGemsBroadPhaseLayerInterface final : public JPH::BroadPhaseLayerInterface {
    public:
        CGemsBroadPhaseLayerInterface() = default;
        ~CGemsBroadPhaseLayerInterface() override = default;

        CLASS_NO_COPY_NO_MOVE(CGemsBroadPhaseLayerInterface)

        [[nodiscard]] JPH::uint GetNumBroadPhaseLayers() const override;
        [[nodiscard]] JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override;
    };

    class CGemsObjectVsBroadPhaseFilter final : public JPH::ObjectVsBroadPhaseLayerFilter {
    public:
        CGemsObjectVsBroadPhaseFilter() = default;
        ~CGemsObjectVsBroadPhaseFilter() override = default;

        CLASS_NO_COPY_NO_MOVE(CGemsObjectVsBroadPhaseFilter)

        [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer objectLayer,JPH::BroadPhaseLayer broadPhaseLayer) const override;
    };

    class CGemsObjectLayerPairFilter final : public JPH::ObjectLayerPairFilter {
    public:
        CGemsObjectLayerPairFilter() = default;
        ~CGemsObjectLayerPairFilter() override = default;

        CLASS_NO_COPY_NO_MOVE(CGemsObjectLayerPairFilter)

        [[nodiscard]] bool ShouldCollide(JPH::ObjectLayer layer1, JPH::ObjectLayer layer2) const override;
    };

    class CGemsPhysicsWorld {
    public:
        CGemsPhysicsWorld();
        ~CGemsPhysicsWorld() = default;

        CLASS_NO_COPY_NO_MOVE(CGemsPhysicsWorld)

        void update(float deltaTime);

        [[nodiscard]] body::CGemsPhysicsBody createBody(const body::settings::CGemsPhysicsBodyCreationSettings &settings, const body::CGemsPhysicsShape &shape, JPH::EMotionType
                                                          motionType = JPH::EMotionType::Dynamic);

        [[nodiscard]] body::CGemsPhysicsBody createBox(const glm::vec3& halfExtent, const glm::vec3& position, JPH::EMotionType motionType = JPH::EMotionType::Dynamic);

        void destroyBody(JPH::BodyID bodyID);

        [[nodiscard]] JPH::BodyInterface& bodyInterface() {
            return _physicsSystem.GetBodyInterface();
        }

        [[nodiscard]] const JPH::BodyInterface& bodyInterface() const {
            return _physicsSystem.GetBodyInterface();
        }

        [[nodiscard]] const CGemsBroadPhaseLayerInterface& broadPhaseLayerInterface() const {
            return _broadPhaseLayerInterface;
        }

        [[nodiscard]] const CGemsObjectVsBroadPhaseFilter& objectVsBroadPhaseFilter() const {
            return _objectVsBroadPhaseFilter;
        }

        [[nodiscard]] const CGemsObjectLayerPairFilter& objectLayerPairFilter() const {
            return _objectLayerPairFilter;
        }

        [[nodiscard]] const JPH::TempAllocatorImpl& tempAllocator() const {
            return _tempAllocator;
        }

        [[nodiscard]] const JPH::JobSystemThreadPool& jobSystem() const {
            return _jobSystem;
        }

        [[nodiscard]] const JPH::PhysicsSystem& physicsSystem() const {
            return _physicsSystem;
        }

    private:
        CGemsBroadPhaseLayerInterface _broadPhaseLayerInterface;
        CGemsObjectVsBroadPhaseFilter _objectVsBroadPhaseFilter;
        CGemsObjectLayerPairFilter _objectLayerPairFilter;
        JPH::TempAllocatorImpl _tempAllocator;
        JPH::JobSystemThreadPool _jobSystem;
        JPH::PhysicsSystem _physicsSystem;
    };
}
