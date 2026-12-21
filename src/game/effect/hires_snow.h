#pragma once

#include "engine/render/texture.h"
#include "engine/effect/screen_effect.h"

#include <random>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

class HiresSnow : public effect::ScreenEffect {
private:
  struct Particle {
    float scale = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    float speed = 0.0f;
    float sinPhase = 0.0f;
    float rotation = 0.0f;
    float alpha = 0.0f;
  };

  render::Texture *overlay = nullptr;
  render::Texture *snow = nullptr;
  render::Subtexture snowFrame;

  std::vector<Particle> particles;
  std::mt19937 random;

  float timer = 0.0f;
  float particleAlpha = 1.0f;
  float particleTarget = 1.0f;

  float nextFloat();
  float nextRange(float min, float max);
  void resetParticle(Particle &particle);

public:
  HiresSnow();

  bool open(asset::AssetScope &assets) override;

  void setParticleTarget(float target);

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
