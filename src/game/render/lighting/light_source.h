#pragma once

#include "engine/math/vec.h"
#include "engine/render/color.h"

namespace celeste::game {

struct LightSource {
  math::Vec2 position{};
  render::Color color{render::Color::WHITE};
  float intensity = 1.0f;
  float startRadius = 0.0f;
  float endRadius = 0.0f;
};

class LightEmitter {
public:
  virtual ~LightEmitter() = default;

  virtual bool getLight(LightSource &light) const = 0;
};

}
