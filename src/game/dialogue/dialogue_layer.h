#pragma once

#include "engine/animation/wiggler.h"
#include "game/asset/dialogue_asset.h"
#include "game/asset/textbox_asset.h"
#include "game/dialogue/dialogue.h"
#include "game/dialogue/portrait_player.h"

#include "engine/script/task_runner.h"
#include "engine/scene/scene_layer.h"

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

namespace celeste::render {
class BitmapFont;
} // namespace celeste::render

namespace celeste::game {

class DialogueLayer : public scene::SceneLayer {
private:
  static constexpr float TYPE_SPEED = 18.0f;

  struct Page {
    std::string speaker;
    DialoguePortrait portrait;
    std::vector<std::string> lines;
    std::size_t characterCount = 0;
  };

  struct Trigger {
    std::string id;
    bool silent = false;
  };

  using Item = std::variant<Page, Trigger>;

  DialogueScript script;
  DialogueTriggerHandler onTrigger;
  std::vector<Item> items;
  DialogueAnchor anchor = DialogueAnchor::Top;

  std::size_t index = 0;
  const Page *visiblePage = nullptr;
  script::TaskScope tasks;
  script::TaskHandle triggerTask;
  script::TaskRunner *taskRunner = nullptr;
  bool triggerRunning = false;
  bool boxVisible = false;
  bool done = false;

  render::BitmapFont *font = nullptr;
  float visibleChars = 0.0f;

  TextboxAsset *textboxes = nullptr;
  PortraitAsset *portraits = nullptr;
  PortraitPlayer portraitPlayer;
  DialoguePortrait currentPortrait;
  animation::Wiggler portraitWiggle;
  bool portraitTyping = false;
  bool portraitBegin = false;

  float lineHeight = 0.0f;
  float innerTextPadding = 0.0f;
  float maxLineWidth = 0.0f;
  float maxLineWidthNoPortrait = 0.0f;
  int linesPerPage = 0;

  void buildItems();
  void addPage(Page page);
  void advance();
  void confirm();
  void applyPortrait(const DialoguePortrait &portrait);
  bool playPortraitAnimation(const char *prefix, bool restart);
  void syncPortraitAnimation();
  void updatePortraitAnimation(float dt);
  void drawPortrait(render::Canvas2D &canvas, float boxX, float boxY) const;

public:
  DialogueLayer(DialogueScript script, DialogueTriggerHandler onTrigger);
  ~DialogueLayer() override;

  bool isDone() const { return this->done; }

  bool onLoad(scene::SceneLayerContext &context) override;
  void onEnter() override {}
  void update(double dt) override;
  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
