#pragma once

#include "engine/scene/scene_layer.h"

#include <string>

namespace celeste::render {
class BitmapFont;
class Canvas2D;
} // namespace celeste::render

namespace celeste::game {

class PrologueEndingLayer : public scene::SceneLayer {
private:
  render::BitmapFont *font = nullptr;
  std::string text;
  float elapsed = 0.0f;
  float ease = 0.0f;

public:
  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override {}

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) const override;

  void setEase(float value) { this->ease = value; }
};

} // namespace celeste::game
