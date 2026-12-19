#pragma once

#include "engine/math/vec.h"

#include <limits>

class PhysicsWorld3D;
class Body3D;

class CharacterController3D {
private:
  PhysicsWorld3D *world = nullptr;
  Body3D *body = nullptr;

  Vec3 velocity;
  float gravityScale = 1.0f;
  float maxFallSpeed = std::numeric_limits<float>::infinity();
  bool applyGravity = true;

  bool grounded = false;
  bool wasGrounded = false;
  float landingSpeed = 0.0f;

  float floorSnapDistance = 0.01f;
  int maxSlides = 4;

public:
  void attach(PhysicsWorld3D &world, Body3D &body);
  void detach();

  void setVelocity(const Vec3 &velocity) { this->velocity = velocity; }
  const Vec3 &getVelocity() const { return this->velocity; }
  Vec3 &getVelocity() { return this->velocity; }

  void setGravityScale(float scale) { this->gravityScale = scale; }
  float getGravityScale() const { return this->gravityScale; }

  void setMaxFallSpeed(float speed) { this->maxFallSpeed = speed; }
  float getMaxFallSpeed() const { return this->maxFallSpeed; }

  void setApplyGravity(bool apply) { this->applyGravity = apply; }

  void setGrounded(bool grounded) { this->grounded = grounded; }
  bool isGrounded() const { return this->grounded; }
  bool wasOnFloor() const { return this->wasGrounded; }
  float getLandingSpeed() const { return this->landingSpeed; }

  bool isBlocked(const Vec3 &direction);

  void step(float dt);

  PhysicsWorld3D *getWorld() const { return this->world; }
  Body3D *getBody() const { return this->body; }

  friend class PhysicsWorld3D;
};
