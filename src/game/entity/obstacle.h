#pragma once

#include "engine/entity/entity.h"

class Player;

class Obstacle : public SimpleEntity2D {
public:
  Obstacle();

  virtual void checkTrigger(Player &player) = 0;

  virtual void trigger() = 0;
};
