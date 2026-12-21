#pragma once

#include "game/dialogue/dialogue.h"
#include "game/asset/dialogue_asset.h"

#include "engine/script/task.h"
#include "engine/scene/scene_layer.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace celeste::render {
class BitmapFont;
class Texture;
} // namespace celeste::render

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
    render::Texture *texture = nullptr;
    float frameWidth = 0.0f;
    float frameHeight = 0.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
  };

  struct Trigger {
    int index = 0;
    bool silent = false;
  };

  using Item = std::variant<Page, Trigger>;

  DialogueScript script;
  DialogueTriggerHandler onTrigger;
  std::vector<Item> items;
  DialogueAnchor anchor = DialogueAnchor::Top;
  std::unordered_map<std::string, BoxStyle> boxes;

  std::size_t index = 0;
  const Page *visiblePage = nullptr;
  script::Task triggerTask;
  bool triggerRunning = false;
  bool boxVisible = false;
  bool done = false;

  render::BitmapFont *font = nullptr;
  float visibleChars = 0.0f;

  void buildItems();
  void addPage(Page page);
  void advance();
  void confirm();

public:
  DialogueLayer(DialogueScript script, DialogueTriggerHandler onTrigger);

  bool isDone() const { return this->done; }

  bool onLoad(scene::SceneLayerContext &context) override;
  void onEnter() override {}
  void update(double dt) override;
  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
