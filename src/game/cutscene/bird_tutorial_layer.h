#pragma once

#include "engine/math/vec.h"
#include "engine/scene/scene_layer.h"

namespace celeste::render {
class BitmapFont;
class Subtexture;
}

namespace celeste::scene {
class SceneLayerStack;
}

namespace celeste::game {

class TextureAtlas;

class BirdTutorialLayer : public scene::SceneLayer {
private:
  render::BitmapFont *font = nullptr;
  TextureAtlas *atlas = nullptr;

  const render::Subtexture *directionIcon = nullptr;
  const render::Subtexture *dashIcon = nullptr;
  scene::SceneLayerStack *layers = nullptr;

  math::Vec2 anchor;
  float scale = 0.0f;

  bool right = false;
  bool up = false;
  bool dashPressed = false;
  bool confirmed = false;
  bool closing = false;

public:
  explicit BirdTutorialLayer(math::Vec2 anchor);

  bool isConfirmed() const { return this->confirmed; }

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override {}

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
