#pragma once

#include "engine/physics/collider.h"
#include "engine/physics/vec.h"

#include <limits>

// 考虑是否采用其他方式描述
enum BodyMode { STATIC, DYNAMIC, KINEMATIC };

class Body2D {
private:
  BodyMode mode = BodyMode::STATIC;

  Vec2 position;
  Vec2 velocity;

  Collider2D collider;

  Vec2 previousPosition;

  float gravityScale = 1.0f;

  float maxFallSpeed = std::numeric_limits<float>::infinity();

  bool grounded = false;
  bool wasGrounded = false;

  float landingSpeed = 0.0f;

  bool collidesTerrian = true;

  bool solid = false;

public:
  Vec2 &getPosition() { return this->position; }
  const Vec2 &getPosition() const { return this->position; }
  void setPosition(const Vec2 position) {
    this->position = position;
    this->previousPosition = position;
  }

  Vec2 &getVelocity() { return this->velocity; }
  const Vec2 &getVelocity() const { return this->velocity; }

  float getGravityScale() { return this->gravityScale; }
  void setGravityScale(float gravityScale) {
    this->gravityScale = gravityScale;
  }

  float getMaxFallSpeed() const { return this->maxFallSpeed; }
  void setMaxFallSpeed(float maxFallSpeed) {
    this->maxFallSpeed = maxFallSpeed;
  }

  Collider2D &getCollider() { return this->collider; }
  const Collider2D &getCollider() const { return this->collider; }

  bool getGrounded() { return this->grounded; }
  void setGrounded(bool isGrounded) { this->grounded = isGrounded; }

  bool getWasGrounded() const { return this->wasGrounded; }

  float getLandingSpeed() const { return this->landingSpeed; }
  void setLandingSpeed(float speed) { this->landingSpeed = speed; }

  bool getCollidesTerrian() const { return this->collidesTerrian; }
  void setCollidesTerrian(bool collides) { this->collidesTerrian = collides; }

  bool getSolid() const { return this->solid; }
  void setSolid(bool solid) { this->solid = solid; }

  BodyMode getMode() { return this->mode; }
  void setMode(BodyMode mode) { this->mode = mode; }

  const Vec2 &getPreviousPosition() const { return this->previousPosition; }
  void beginStep() {
    this->previousPosition = this->position;
    this->wasGrounded = this->grounded;
  }
};

struct Contact2D {
  Body2D *a = nullptr;
  Body2D *b = nullptr;
};

class Body3D {};
