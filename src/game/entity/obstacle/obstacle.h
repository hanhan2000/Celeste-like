#pragma once

#include "engine/entity/physics_entity.h"

namespace celeste::game {

class Player;

class Obstacle : public entity::PhysicsEntity2D {
public:
  virtual void checkTrigger(Player &player) = 0;

  virtual void trigger() = 0;

  virtual void present(float alpha) = 0;
};

} // namespace celeste::game
