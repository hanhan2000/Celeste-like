#pragma once

#include "engine/physics/collider2d.h"

#include <deque>
#include <vector>

namespace celeste::physics {

class PhysicsWorld2D;
class Collider2D;
class CustomPhysicsCallback2D;

class Body2D {
  friend class Collider2D;
  friend class PhysicsWorld2D;
  friend class CharacterController2D;

private:
  PhysicsWorld2D *world = nullptr;

  BodyMode mode = BodyMode::Static;
  bool enabled = true;
  bool externallyDriven = false;

  core::Transform2D transform;
  core::Transform2D previousTransform;

  math::Vec2 velocity;
  float angularVelocity = 0.0f;
  math::Vec2 force;

  float gravityScale = 1.0f;
  float linearDamping = 0.0f;
  float angularDamping = 0.0f;

  float mass = 1.0f;
  float inverseMass = 1.0f;

  bool fixedRotation = false;

  CollisionFilter filter;
  std::deque<Collider2D> colliders;
  std::vector<CustomPhysicsCallback2D *> customPhysicsCallbacks;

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

  const core::Transform2D &getTransform() const { return this->transform; }
  void setTransform(const core::Transform2D &transform);

  const math::Vec2 &getPosition() const {
    return this->transform.getPosition();
  }
  void setPosition(const math::Vec2 &position);
  float getRotation() const { return this->transform.getRotation(); }
  void setRotation(float rotation);

  const core::Transform2D &getPreviousTransform() const {
    return this->previousTransform;
  }

  math::Vec2 getRenderPosition(float alpha) const;
  float getRenderRotation(float alpha) const;

  const math::Vec2 &getVelocity() const { return this->velocity; }
  math::Vec2 &getVelocity() { return this->velocity; }
  void setVelocity(const math::Vec2 &velocity);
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
    return this->mode == BodyMode::Dynamic && this->enabled ? this->inverseMass
                                                            : 0.0f;
  }

  void setFixedRotation(bool fixed) { this->fixedRotation = fixed; }
  bool isFixedRotation() const { return this->fixedRotation; }

  CollisionFilter &getFilter() { return this->filter; }
  const CollisionFilter &getFilter() const { return this->filter; }

  Collider2D &addCollider(Shape2DPtr shape, const math::Vec2 &offset = {},
                          float rotation = 0.0f);
  Collider2D &addBoxCollider(const math::Vec2 &size,
                             const math::Vec2 &offset = {});
  Collider2D &addBoxColliderFromTopLeft(const math::Vec2 &size,
                                        const math::Vec2 &topLeft = {});
  void clearColliders();
  const std::deque<Collider2D> &getColliders() const { return this->colliders; }

  AABB2D getBounds() const;
  math::Vec2 getBoundsSize() const;

  void applyForce(const math::Vec2 &force);
  void applyImpulse(const math::Vec2 &impulse);

  void addCustomPhysics(CustomPhysicsCallback2D &callback);
  void removeCustomPhysics(CustomPhysicsCallback2D &callback);
  const std::vector<CustomPhysicsCallback2D *> &
  getCustomPhysicsCallbacks() const {
    return this->customPhysicsCallbacks;
  }

private:
  void integratePosition(float dt);
};

} // namespace celeste::physics
