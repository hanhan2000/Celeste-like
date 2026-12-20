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

  void step(float dt);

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

  PhysicsWorld2D *getWorld() const { return this->world; }
  Body2D *getBody() const { return this->body; }
};

} // namespace celeste::physics
