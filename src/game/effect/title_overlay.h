#pragma once

#include "engine/effect/screen_effect.h"

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class Canvas2D;
class Texture;
} // namespace celeste::render

namespace celeste::game {

class TitleOverlay : public effect::ScreenEffect {
private:
  render::Texture *overlay = nullptr;
  float timer = 0.0f;
  float alpha = 1.0f;

public:
  TitleOverlay();

  bool open(asset::AssetScope &assets) override;

  void setAlpha(float value);

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
