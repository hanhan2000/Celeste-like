#pragma once

#include "engine/entity/entity2d.h"

namespace celeste::game {

class Decorator : public entity::Entity2D {
public:
  virtual void present(float alpha) {}
};

} // namespace celeste::game
