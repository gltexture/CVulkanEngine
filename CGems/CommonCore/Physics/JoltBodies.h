//
// Created by gltex on 20.11.2026.
//

#pragma once

#include <cstdint>
#include <vector>

#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/MotionType.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include "CommonCore/Utility/System.h"

namespace cgems::physics{
    class CGemsPhysicsWorld;
}

namespace cgems::physics {
    struct CGemsPhysicsBodyCreationSettings {
        glm::vec3 position {0.0f};
        glm::quat rotation {1.0f, 0.0f, 0.0f, 0.0f};
        JPH::EMotionType motionType {JPH::EMotionType::Dynamic};
        float friction {0.2f};
        float restitution {0.0f};
        float gravityFactor {1.0f};
        float linearDamping {0.05f};
        float angularDamping {0.05f};
        float mass {1.0f};
    };

    class CGemsPhysicsShape {
    public:
        explicit CGemsPhysicsShape(JPH::RefConst<JPH::Shape> shape);

        [[nodiscard]] JPH::RefConst<JPH::Shape> shape() const {
            return _shape;
        }

    private:
        JPH::RefConst<JPH::Shape> _shape;
    };

    class CGemsPhysicsBody {
    public:
        CGemsPhysicsBody(CGemsPhysicsWorld& world, std::string_view name, JPH::BodyID bodyID);
        ~CGemsPhysicsBody();

        CLASS_NO_COPY_NO_MOVEASSIGN(CGemsPhysicsBody)
        CGemsPhysicsBody(CGemsPhysicsBody&& other) noexcept : _physicsWorld(other._physicsWorld), _bodyID(other._bodyID) {}

        explicit operator JPH::BodyID() const {
            return _bodyID;
        }

        [[nodiscard]] JPH::BodyID bodyID() const {
            return _bodyID;
        }

        void setPosition(const glm::vec3& position) const;
        void setRotation(const glm::quat& rotation) const;

        [[nodiscard]] glm::vec3 position() const;
        [[nodiscard]] glm::quat rotation() const;

        void setLinearVelocity(const glm::vec3& velocity) const;
        [[nodiscard]] glm::vec3 linearVelocity() const;

        void setAngularVelocity(const glm::vec3& velocity) const;
        [[nodiscard]] glm::vec3 angularVelocity() const;

        void addForce(const glm::vec3& force) const;
        void addImpulse(const glm::vec3& impulse) const;

        void activate() const;
        void deactivate() const;

        [[nodiscard]] std::string toString() const;

        [[nodiscard]] const std::string& name() const {
            return _name;
        }

    private:
        std::string _name;
        CGemsPhysicsWorld& _physicsWorld;
        JPH::BodyID _bodyID;
    };

    namespace util {
        CGemsPhysicsShape createBox(const glm::vec3& halfExtent);
        CGemsPhysicsShape createSphere(float radius);
        CGemsPhysicsShape createCapsule(float halfHeight, float radius);
        CGemsPhysicsShape createCylinder(float halfHeight, float radius);
        CGemsPhysicsShape createTaperedCapsule(float halfHeight, float topRadius, float bottomRadius);
        CGemsPhysicsShape createTaperedCylinder(float halfHeight, float topRadius, float bottomRadius);
        CGemsPhysicsShape createConvexHull(const std::vector<glm::vec3>& points);
        CGemsPhysicsShape createMesh(const std::vector<glm::vec3>& vertices, const std::vector<uint32_t>& indices);
        CGemsPhysicsShape createPlane(const glm::vec3& normal, float distance);
        [[nodiscard]] JPH::BodyCreationSettings buildSettings(const JPH::Shape *shape, const CGemsPhysicsBodyCreationSettings &settings, JPH::ObjectLayer objectLayer);
    }
}