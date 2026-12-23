#pragma once

#include "engine/scene/scene_layer.h"
#include "game/scene/overworld/chapter_select/chapter_select_types.h"
#include "game/scene/overworld/chapter_select/chapter_select_view.h"

#include <vector>

namespace celeste::scene {
class SceneLayerContext;
}

namespace celeste::game {

class ChapterSelectLayer : public scene::SceneLayer {
private:
  const std::vector<ChapterData> &chapters;
  ChapterSelectCallbacks callbacks;
  ChapterSelectView view;

  std::vector<ChapterSelectIconVisual> icons;
  std::vector<bool> unlocked;
  int selectedIndex = 0;
  bool showingPanel = false;
  bool leaving = false;
  bool markerHidden = true;
  float panelEase = 0.0f;
  float flipEase = 0.0f;
  float scarfEase = 0.0f;
  float time = 0.0f;
  float markerTime = 0.0f;
  float newWiggleTimer = 0.0f;
  float inputDelay = 0.0f;
  float shakeTime = 0.0f;
  float enterTime = 0.0f;
  float leaveTime = 0.0f;
  bool exitIcons = false;
  bool exitNotified = false;

  void changeSelection(int index);
  int findSelectable(int from, int step) const;
  void handleLeft();
  void handleRight();
  void handleConfirm();
  void handleCancel();
  void startLeaving(bool hideIcons);
  void openPanel();

public:
  ChapterSelectLayer(const std::vector<ChapterData> &chapters,
                     ChapterSelectCallbacks callbacks, int initialIndex);

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override;

  void update(double dt) override;

  bool isExiting() const override { return this->leaving; }

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
