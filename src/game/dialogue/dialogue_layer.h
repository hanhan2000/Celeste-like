#pragma once

#include "engine/scene/scene_layer.h"

#include <cstddef>
#include <string>
#include <vector>

namespace celeste::asset {
class BitmapFont;
}

namespace celeste::game {

class DialogueLayer : public scene::SceneLayer {
private:
  static constexpr float TYPE_SPEED = 18.0f;

  std::vector<std::string> lines;
  std::size_t index = 0;
  bool done = false;

  asset::BitmapFont *font = nullptr;
  float visibleChars = 0.0f;

  void confirm();

public:
  explicit DialogueLayer(std::vector<std::string> lines);

  bool isDone() const { return this->done; }

  bool onLoad(scene::SceneLayerContext &context) override;
  void onEnter() override {}
  void update(double dt) override;
  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
