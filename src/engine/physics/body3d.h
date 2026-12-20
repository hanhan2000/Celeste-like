#pragma once

#include "engine/physics/collider3d.h"

#include <deque>

namespace celeste::physics {

class PhysicsWorld3D;
class Collider3D;

class Body3D {
  friend class Collider3D;
  friend class PhysicsWorld3D;
  friend class CharacterController3D;

private:
  PhysicsWorld3D *world = nullptr;

  BodyMode mode = BodyMode::Static;
  bool enabled = true;
  bool externallyDriven = false;

  core::Transform3D transform;
  core::Transform3D previousTransform;

  math::Vec3 velocity;
  math::Vec3 angularVelocity;
  math::Vec3 force;

  float gravityScale = 1.0f;
  float linearDamping = 0.0f;
  float angularDamping = 0.0f;

  float mass = 1.0f;
  float inverseMass = 1.0f;

  bool fixedRotation = false;

  CollisionFilter filter;
  std::deque<Collider3D> colliders;

  void markDirty();

public:
  Body3D() = default;
  ~Body3D();

  Body3D(const Body3D &) = delete;
  Body3D &operator=(const Body3D &) = delete;

  void attach(PhysicsWorld3D &world);
  void detach();
  bool isAttached() const { return this->world != nullptr; }

  void setMode(BodyMode mode);
  BodyMode getMode() const { return this->mode; }

  void setEnabled(bool enabled);
  bool isEnabled() const { return this->enabled; }

  const core::Transform3D &getTransform() const { return this->transform; }
  void setTransform(const core::Transform3D &transform);

  const math::Vec3 &getPosition() const { return this->transform.getPosition(); }
  void setPosition(const math::Vec3 &position);

  const math::Quat &getRotation() const { return this->transform.getRotation(); }
  void setRotation(const math::Quat &rotation);

  const core::Transform3D &getPreviousTransform() const {
    return this->previousTransform;
  }

  core::Transform3D getRenderTransform(float alpha) const;

  const math::Vec3 &getVelocity() const { return this->velocity; }
  math::Vec3 &getVelocity() { return this->velocity; }
  void setVelocity(const math::Vec3 &velocity);

  const math::Vec3 &getAngularVelocity() const { return this->angularVelocity; }
  math::Vec3 &getAngularVelocity() { return this->angularVelocity; }
  void setAngularVelocity(const math::Vec3 &angularVelocity);

  void setGravityScale(float scale) { this->gravityScale = scale; }
  float getGravityScale() const { return this->gravityScale; }

  void setLinearDamping(float damping) { this->linearDamping = damping; }
  float getLinearDamping() const { return this->linearDamping; }
  void setAngularDamping(float damping) { this->angularDamping = damping; }
  float getAngularDamping() const { return this->angularDamping; }

  void setMass(float mass);
  float getMass() const { return this->mass; }
  float getInverseMass() const {
    return this->mode == BodyMode::Dynamic && this->enabled ? this->inverseMass
                                                            : 0.0f;
  }

  void setFixedRotation(bool fixed) { this->fixedRotation = fixed; }
  bool isFixedRotation() const { return this->fixedRotation; }

  CollisionFilter &getFilter() { return this->filter; }
  const CollisionFilter &getFilter() const { return this->filter; }

  Collider3D &addCollider(Shape3DPtr shape, const math::Vec3 &offset = {},
                          const math::Quat &rotation = {});
  Collider3D &addBoxCollider(const math::Vec3 &size, const math::Vec3 &offset = {});
  void clearColliders();
  const std::deque<Collider3D> &getColliders() const { return this->colliders; }

  AABB3D getBounds() const;
  math::Vec3 getBoundsSize() const;

  void applyForce(const math::Vec3 &force);
  void applyImpulse(const math::Vec3 &impulse);

private:
  void integratePosition(float dt);
};

} // namespace celeste::physics
