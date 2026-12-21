#pragma once

#include "game/asset/dialogue_asset.h"

#include "engine/scene/scene_layer.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace celeste::asset {
class BitmapFont;
class Texture;
}

namespace celeste::game {

class DialogueLayer : public scene::SceneLayer {
private:
  static constexpr float TYPE_SPEED = 18.0f;

  struct Page {
    std::string speaker;
    std::vector<std::string> lines;
    std::size_t characterCount = 0;
  };

  struct BoxStyle {
    asset::Texture *texture = nullptr;
    float frameWidth = 0.0f;
    float frameHeight = 0.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
  };

  std::vector<DialogueLine> entries;
  std::vector<Page> pages;
  std::unordered_map<std::string, BoxStyle> boxes;

  std::size_t index = 0;
  bool done = false;

  asset::BitmapFont *font = nullptr;
  float visibleChars = 0.0f;

  void buildPages();
  void confirm();

public:
  explicit DialogueLayer(std::vector<DialogueLine> entries);

  bool isDone() const { return this->done; }

  bool onLoad(scene::SceneLayerContext &context) override;
  void onEnter() override {}
  void update(double dt) override;
  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
