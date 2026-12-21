#pragma once

#include "engine/scene/scene_layer.h"

namespace celeste::render {
class BitmapFont;
}

namespace celeste::game {

class BirdTutorialLayer : public scene::SceneLayer {
private:
  render::BitmapFont *font = nullptr;

  bool right = false;
  bool up = false;
  bool dashPressed = false;
  bool confirmed = false;

public:
  bool isConfirmed() const { return this->confirmed; }

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override {}

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
