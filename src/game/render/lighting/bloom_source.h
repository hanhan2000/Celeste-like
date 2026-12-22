#pragma once

#include "engine/math/vec.h"

namespace celeste::game {

struct BloomSource {
  math::Vec2 position{};
  float alpha = 1.0f;
  float radius = 0.0f;
};

class BloomEmitter {
public:
  virtual ~BloomEmitter() = default;

  virtual bool getBloom(BloomSource &bloom) const = 0;
};

}
