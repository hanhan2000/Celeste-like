#pragma once

#include "engine/entity/entity.h"

class Decorator : public Entity2D {
public:
  virtual void present(float alpha) {}
};
