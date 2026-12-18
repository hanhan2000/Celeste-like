#pragma once

#include "engine/entity/entity.h"

class Player;

class Obstacle : public PhysicsEntity2D {
public:
  virtual void checkTrigger(Player &player) = 0;

  virtual void trigger() = 0;

  virtual void present(float alpha) = 0;
};
