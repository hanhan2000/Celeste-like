#pragma once

#include "engine/physics/vec.h"
#include <nlohmann/detail/input/position_t.hpp>

// 考虑是否采用其他方式描述
enum BodyMode { STATIC, DYNAMIC, KINEMATIC };

class Body2D {
private:
  BodyMode mode;

  Vec2 position;
  Vec2 velocity;
  Vec2 size;

  float gravityScale = 1.0f;

  bool grounded = false;

  bool collidesTerrian = true;

public:
  Vec2 &getPosition() { return this->position; }
  const Vec2 &getPosition() const { return this->position; }

  Vec2 &getVelocity() { return this->velocity; }
  const Vec2 &getVelocity() const { return this->velocity; }

  float getGravityScale() { return this->gravityScale; }

  Vec2 getSize() const { return this->size; }

  bool getGrounded() { return this->grounded; }
  void setGrounded(bool isGrounded) { this->grounded = isGrounded; }

  bool getCollidesTerrian() { return this->collidesTerrian; }
  void setCollidesTerrian(bool collides) { this->collidesTerrian = collides; }

  BodyMode getMode() { return this->mode; }
  void setMode(BodyMode mode) { this->mode = mode; }
};

class Body3D {};

struct Contact2D {
  Body2D *a = nullptr;
  Body2D *b = nullptr;
};
