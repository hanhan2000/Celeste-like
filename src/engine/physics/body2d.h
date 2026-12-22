#pragma once

#include "engine/physics/collider2d.h"

#include <deque>
#include <functional>

namespace celeste::physics {

class PhysicsWorld2D;
class Collider2D;

class Body2D {
  friend class Collider2D;
  friend class PhysicsWorld2D;
  friend class CharacterController2D;

public:
  using PushBlockedHandler =
      std::function<bool(const math::Vec2 &displacement, const Body2D &pusher)>;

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
  bool pusher = false;
  bool pushable = false;
  PushBlockedHandler pushBlockedHandler;

  CollisionFilter filter;
  std::deque<Collider2D> colliders;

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

  void resetInterpolation();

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

  // 主动推开挡路物体的运动学体
  void setPusher(bool value) { this->pusher = value; }
  bool isPusher() const { return this->pusher; }

  // 允许被 pusher 推动的物体
  void setPushable(bool value) { this->pushable = value; }
  bool isPushable() const { return this->pushable; }

  // pusher 推不动时调用；返回 true 表示已消除阻挡
  void setPushBlockedHandler(PushBlockedHandler handler);
  bool hasPushBlockedHandler() const {
    return this->pushBlockedHandler != nullptr;
  }
  bool handlePushBlocked(const math::Vec2 &displacement,
                         const Body2D &pusher);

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

private:
  void integratePosition(float dt);
};

} // namespace celeste::physics
