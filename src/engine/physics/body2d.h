#pragma once

#include "engine/physics/collider2d.h"

#include <vector>

class PhysicsWorld2D;

class Body2D {
private:
  PhysicsWorld2D *world = nullptr;

  BodyMode mode = BodyMode::Static;
  bool enabled = true;
  bool externallyDriven = false;

  Transform2D transform;
  Transform2D previousTransform;

  Vec2 velocity;
  float angularVelocity = 0.0f;
  Vec2 force;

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
  std::vector<Collider2D> colliders;

  void markDirty();

public:
  Body2D() = default;
  ~Body2D();

  Body2D(const Body2D &) = delete;
  Body2D &operator=(const Body2D &) = delete;

  void attach(PhysicsWorld2D &world);
  void detach();
  bool isAttached() const { return this->world != nullptr; }

  void setMode(BodyMode mode);
  BodyMode getMode() const { return this->mode; }

  void setEnabled(bool enabled);
  bool isEnabled() const { return this->enabled; }

  const Transform2D &getTransform() const { return this->transform; }
  Transform2D &getTransform() { return this->transform; }
  void setTransform(const Transform2D &transform);

  const Vec2 &getPosition() const { return this->transform.getPosition(); }
  void setPosition(const Vec2 &position);
  float getRotation() const { return this->transform.getRotation(); }
  void setRotation(float rotation);

  const Transform2D &getPreviousTransform() const {
    return this->previousTransform;
  }

  Vec2 getRenderPosition(float alpha) const;
  float getRenderRotation(float alpha) const;

  const Vec2 &getVelocity() const { return this->velocity; }
  Vec2 &getVelocity() { return this->velocity; }
  void setVelocity(const Vec2 &velocity);
  float getAngularVelocity() const { return this->angularVelocity; }
  void setAngularVelocity(float angularVelocity);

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

  Collider2D &addCollider(Shape2DPtr shape, const Vec2 &offset = {},
                          float rotation = 0.0f);
  Collider2D &addBoxCollider(const Vec2 &size, const Vec2 &offset = {});
  void clearColliders();
  const std::vector<Collider2D> &getColliders() const {
    return this->colliders;
  }
  std::vector<Collider2D> &getColliders() { return this->colliders; }

  AABB2D getBounds() const;
  Vec2 getBoundsSize() const;

  void applyForce(const Vec2 &force);
  void applyImpulse(const Vec2 &impulse);

  void markExternallyDriven(bool driven) { this->externallyDriven = driven; }
  bool isExternallyDriven() const { return this->externallyDriven; }

  void beginStep();
  void integratePosition(float dt);

  friend class PhysicsWorld2D;
};
