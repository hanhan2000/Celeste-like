#pragma once

#include "engine/render/texture.h"
#include "engine/effect/screen_effect.h"

#include <random>
#include <vector>

namespace celeste::asset {
class AssetScope;
} // namespace celeste::asset

namespace celeste::render {
class Canvas2D;
} // namespace celeste::render

namespace celeste::game {

class Snowfall : public effect::ScreenEffect {
private:
  struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float scale = 0.0f;
    float speed = 0.0f;
    float swayPhase = 0.0f;
    float rotation = 0.0f;
    float alpha = 0.0f;
  };

  render::Texture *snow = nullptr;
  render::Subtexture snowFrame;

  std::vector<Particle> particles;
  std::mt19937 random;

  float nextFloat();
  float nextRange(float min, float max);
  void resetParticle(Particle &particle, bool initial);

public:
  Snowfall();

  bool open(asset::AssetScope &assets) override;

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
