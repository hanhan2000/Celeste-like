#pragma once

#include "engine/math/vec.h"

#include <limits>

class PhysicsWorld2D;
class Body2D;

class CharacterController2D {
private:
  PhysicsWorld2D *world = nullptr;
  Body2D *body = nullptr;

  Vec2 velocity;
  float gravityScale = 1.0f;
  float maxFallSpeed = std::numeric_limits<float>::infinity();
  bool applyGravity = true;

  bool grounded = false;
  bool wasGrounded = false;
  float landingSpeed = 0.0f;
  bool hitCeiling = false; // 最近一次物理步是否向上撞到天花板

  float floorSnapDistance = 0.01f;
  int maxSlides = 4;

public:
  void attach(PhysicsWorld2D &world, Body2D &body);
  void detach();

  void setVelocity(const Vec2 &velocity) { this->velocity = velocity; }
  const Vec2 &getVelocity() const { return this->velocity; }
  Vec2 &getVelocity() { return this->velocity; }

  void setGravityScale(float scale) { this->gravityScale = scale; }
  float getGravityScale() const { return this->gravityScale; }

  void setMaxFallSpeed(float speed) { this->maxFallSpeed = speed; }
  float getMaxFallSpeed() const { return this->maxFallSpeed; }

  void setApplyGravity(bool apply) { this->applyGravity = apply; }

  void setGrounded(bool grounded) { this->grounded = grounded; }
  bool isGrounded() const { return this->grounded; }
  bool wasOnFloor() const { return this->wasGrounded; }
  bool didHitCeiling() const { return this->hitCeiling; }
  float getLandingSpeed() const { return this->landingSpeed; }

  bool isBlocked(const Vec2 &direction);

  void step(float dt);

  PhysicsWorld2D *getWorld() const { return this->world; }
  Body2D *getBody() const { return this->body; }

  friend class PhysicsWorld2D;
};
