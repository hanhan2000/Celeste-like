#pragma once

#include "engine/math/vec.h"

#include <limits>

namespace celeste::physics {

class PhysicsWorld2D;
class Body2D;

class CharacterController2D {
  friend class PhysicsWorld2D;

private:
  PhysicsWorld2D *world = nullptr;
  Body2D *body = nullptr;

  math::Vec2 velocity;
  float gravityScale = 1.0f;
  float maxFallSpeed = std::numeric_limits<float>::infinity();

  bool grounded = false;
  bool previousGrounded = false;
  float landingSpeed = 0.0f;
  bool hitCeiling = false; // 最近一次物理步是否向上撞到天花板

  Body2D *support = nullptr;
  // 游戏逻辑声明的持续支撑体，例如抓墙时贴着移动实体
  Body2D *externalSupport = nullptr;
  math::Vec2 supportVelocity;
  math::Vec2 lastSupportVelocity;
  float supportVelocityTimer = 0.0f;

  static constexpr float SUPPORT_VELOCITY_GRACE_TIME = 0.16f;

  void step(float dt);
  void postStep(float dt);
  void followSupport(const Body2D &support,
                     const math::Vec2 &displacement);
  void updateSupportVelocity(const math::Vec2 &velocity, float dt);

public:
  ~CharacterController2D();

  void attach(PhysicsWorld2D &world, Body2D &body);
  void detach();

  const math::Vec2 &getVelocity() const { return this->velocity; }
  math::Vec2 &getVelocity() { return this->velocity; }

  void setGravityScale(float scale) { this->gravityScale = scale; }
  float getGravityScale() const { return this->gravityScale; }

  void setMaxFallSpeed(float speed) { this->maxFallSpeed = speed; }
  float getMaxFallSpeed() const { return this->maxFallSpeed; }

  bool isGrounded() const { return this->grounded; }
  bool wasGrounded() const { return this->previousGrounded; }
  bool didHitCeiling() const { return this->hitCeiling; }
  float getLandingSpeed() const { return this->landingSpeed; }

  const math::Vec2 &getSupportVelocity() const;
  void clearSupportVelocity();
  void setExternalSupport(Body2D *support) { this->externalSupport = support; }

  PhysicsWorld2D *getWorld() const { return this->world; }
  Body2D *getBody() const { return this->body; }
};

} // namespace celeste::physics
