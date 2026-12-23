#pragma once

#include "engine/render/color.h"
#include "game/asset/map_asset.h"

#include <random>
#include <vector>

namespace celeste::render {
class Canvas2D;
}

namespace celeste::game {

struct BackdropContext;

// 章节 Style 中的 snowBg/snowFg，对应原版 Snow : Backdrop。
class SnowBackdrop {
private:
  struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 0.0f;
    float sinPhase = 0.0f;
    int color = 0;
  };

  std::vector<Particle> particles;
  const render::Color *colors = nullptr;
  float speedMin = 0.0f;
  float speedMax = 0.0f;
  BackdropSettings settings;
  std::mt19937 random;
  bool visible = true;
  float visibleFade = 1.0f;
  float linearFade = 1.0f;
  float alpha = 1.0f;

  float nextFloat();
  float nextRange(float min, float max);
  void resetParticle(Particle &particle);
  bool isSourceVisible(const BackdropContext &context) const;

public:
  SnowBackdrop(bool foreground, const BackdropSettings &settings);

  void setAlpha(float alpha) { this->alpha = alpha; }
  float getAlpha() const { return this->alpha; }

  void update(float dt, const BackdropContext &context);

  void draw(render::Canvas2D &canvas, int depth) const;
};

} // namespace celeste::game
