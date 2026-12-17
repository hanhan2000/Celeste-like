#pragma once

#include "engine/core/transform.h"
#include "engine/physics/collider.h"
#include "engine/physics/vec.h"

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

  bool grounded = false;

  bool collidesTerrian = true;

  bool solid = false;

  Transform2D *transform = nullptr;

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

  Collider2D &getCollider() { return this->collider; }
  const Collider2D &getCollider() const { return this->collider; }

  bool getGrounded() { return this->grounded; }
  void setGrounded(bool isGrounded) { this->grounded = isGrounded; }

  bool getCollidesTerrian() const { return this->collidesTerrian; }
  void setCollidesTerrian(bool collides) { this->collidesTerrian = collides; }

  bool getSolid() const { return this->solid; }
  void setSolid(bool solid) { this->solid = solid; }

  BodyMode getMode() { return this->mode; }
  void setMode(BodyMode mode) { this->mode = mode; }

  void attachTransform(Transform2D *transform) { this->transform = transform; }
  Transform2D *getTransform() { return this->transform; }
  const Transform2D *getTransform() const { return this->transform; }

  const Vec2 &getPreviousPosition() const { return this->previousPosition; }
  void beginStep() { this->previousPosition = this->position; }
};

struct Contact2D {
  Body2D *a = nullptr;
  Body2D *b = nullptr;
};

class Body3D {};
