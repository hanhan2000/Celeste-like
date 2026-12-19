#pragma once

#include "engine/physics/collider3d.h"

#include <vector>

class PhysicsWorld3D;

class Body3D {
private:
  PhysicsWorld3D *world = nullptr;

  BodyMode mode = BodyMode::Static;
  bool enabled = true;
  bool externallyDriven = false;

  Transform3D transform;
  Transform3D previousTransform;

  Vec3 velocity;
  Vec3 angularVelocity;
  Vec3 force;

  float gravityScale = 1.0f;
  float linearDamping = 0.0f;
  float angularDamping = 0.0f;

  float mass = 1.0f;
  float inverseMass = 1.0f;
  float inertia = 1.0f;
  float inverseInertia = 1.0f;

  bool fixedRotation = false;
  bool continuous = false;

  CollisionFilter filter;
  std::vector<Collider3D> colliders;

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

  const Transform3D &getTransform() const { return this->transform; }
  Transform3D &getTransform() { return this->transform; }
  void setTransform(const Transform3D &transform);

  const Vec3 &getPosition() const { return this->transform.getPosition(); }
  void setPosition(const Vec3 &position);

  const Quat &getRotation() const { return this->transform.getRotation(); }
  void setRotation(const Quat &rotation);

  const Transform3D &getPreviousTransform() const {
    return this->previousTransform;
  }

  Transform3D getRenderTransform(float alpha) const;

  const Vec3 &getVelocity() const { return this->velocity; }
  Vec3 &getVelocity() { return this->velocity; }
  void setVelocity(const Vec3 &velocity);

  const Vec3 &getAngularVelocity() const { return this->angularVelocity; }
  Vec3 &getAngularVelocity() { return this->angularVelocity; }
  void setAngularVelocity(const Vec3 &angularVelocity);

  void setGravityScale(float scale) { this->gravityScale = scale; }
  float getGravityScale() const { return this->gravityScale; }

  void setLinearDamping(float damping) { this->linearDamping = damping; }
  float getLinearDamping() const { return this->linearDamping; }
  void setAngularDamping(float damping) { this->angularDamping = damping; }
  float getAngularDamping() const { return this->angularDamping; }

  void setMass(float mass);
  float getMass() const { return this->mass; }
  float getInverseMass() const {
    return this->mode == BodyMode::Dynamic && this->enabled
               ? this->inverseMass
               : 0.0f;
  }

  void setInertia(float inertia);
  float getInertia() const { return this->inertia; }
  float getInverseInertia() const {
    return this->mode == BodyMode::Dynamic && this->enabled &&
                   !this->fixedRotation
               ? this->inverseInertia
               : 0.0f;
  }

  void setFixedRotation(bool fixed) { this->fixedRotation = fixed; }
  bool isFixedRotation() const { return this->fixedRotation; }
  void setContinuous(bool continuous) { this->continuous = continuous; }
  bool isContinuous() const { return this->continuous; }

  CollisionFilter &getFilter() { return this->filter; }
  const CollisionFilter &getFilter() const { return this->filter; }

  Collider3D &addCollider(Shape3DPtr shape, const Vec3 &offset = {},
                          const Quat &rotation = {});
  Collider3D &addBoxCollider(const Vec3 &size, const Vec3 &offset = {});
  void clearColliders();
  const std::vector<Collider3D> &getColliders() const {
    return this->colliders;
  }
  std::vector<Collider3D> &getColliders() { return this->colliders; }

  AABB3D getBounds() const;
  Vec3 getBoundsSize() const;

  void applyForce(const Vec3 &force);
  void applyImpulse(const Vec3 &impulse);

  void markExternallyDriven(bool driven) { this->externallyDriven = driven; }
  bool isExternallyDriven() const { return this->externallyDriven; }

  void beginStep();
  void integratePosition(float dt);

  friend class PhysicsWorld3D;
};
