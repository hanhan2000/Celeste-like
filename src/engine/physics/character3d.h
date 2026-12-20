#pragma once

#include "engine/math/vec.h"

#include <limits>

namespace celeste::physics {

class PhysicsWorld3D;
class Body3D;

class CharacterController3D {
  friend class PhysicsWorld3D;

private:
  PhysicsWorld3D *world = nullptr;
  Body3D *body = nullptr;

  math::Vec3 velocity;
  float gravityScale = 1.0f;
  float maxFallSpeed = std::numeric_limits<float>::infinity();

  bool grounded = false;
  bool previousGrounded = false;
  float landingSpeed = 0.0f;
  bool hitCeiling = false;

  void step(float dt);

public:
  ~CharacterController3D();

  void attach(PhysicsWorld3D &world, Body3D &body);
  void detach();

  const math::Vec3 &getVelocity() const { return this->velocity; }
  math::Vec3 &getVelocity() { return this->velocity; }

  void setGravityScale(float scale) { this->gravityScale = scale; }
  float getGravityScale() const { return this->gravityScale; }

  void setMaxFallSpeed(float speed) { this->maxFallSpeed = speed; }
  float getMaxFallSpeed() const { return this->maxFallSpeed; }

  bool isGrounded() const { return this->grounded; }
  bool wasGrounded() const { return this->previousGrounded; }
  bool didHitCeiling() const { return this->hitCeiling; }
  float getLandingSpeed() const { return this->landingSpeed; }

  PhysicsWorld3D *getWorld() const { return this->world; }
  Body3D *getBody() const { return this->body; }
};

} // namespace celeste::physics
