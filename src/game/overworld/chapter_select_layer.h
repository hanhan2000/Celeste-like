#pragma once

#include "engine/scene/scene_layer.h"

#include <functional>
#include <vector>

namespace celeste::render {
class BitmapFont;
class Subtexture;
class Texture;
} // namespace celeste::render

namespace celeste::scene {
class SceneLayerContext;
}

namespace celeste::game {

class TextureAtlas;
class ChapterSelectLayer;
struct ChapterData;

struct ChapterPanelStats {
  int deaths = 0;
  double playTimeSeconds = 0.0;
  bool completed = false;
};

struct ChapterSelectCallbacks {
  std::function<bool(int)> isUnlocked;
  std::function<ChapterPanelStats(int)> getStats;
  std::function<bool(int, float &, float &)> markerScreenPosition;
  std::function<bool()> isCameraIdle;
  std::function<void(int)> areaSelected;
  std::function<void(int)> panelOpened;
  std::function<void(int)> panelClosed;
  std::function<bool(int)> enterChapter;
  std::function<bool()> backToTitle;
  std::function<void(ChapterSelectLayer *)> exitFinished;
  std::function<void(const char *)> playSound;
};

class ChapterSelectLayer : public scene::SceneLayer {
private:
  struct IconVisual {
    float x = 0.0f;
    float y = 0.0f;
    float sizeEase = 0.0f;
    float leaveFromY = 0.0f;
  };

  const std::vector<ChapterData> &chapters;
  ChapterSelectCallbacks callbacks;
  TextureAtlas *atlas = nullptr;
  render::BitmapFont *font = nullptr;
  render::BitmapFont *hintFont = nullptr;
  render::Texture *markerBackpackTexture = nullptr;
  render::Texture *markerNoBackpackTexture = nullptr;

  std::vector<IconVisual> icons;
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

  float idleX(int index) const;
  float idleY(int index) const;
  float panelX() const;
  float panelHeight(const ChapterPanelStats &stats) const;
  float shakeOffset() const;

  void changeSelection(int index);
  int findSelectable(int from, int step) const;
  bool isChapterNew(int index) const;
  void handleLeft();
  void handleRight();
  void handleConfirm();
  void handleCancel();
  void startLeaving(bool hideIcons);
  void openPanel();
  const ChapterData *selectedChapter() const;

  void drawPanel(render::Canvas2D &canvas) const;
  void drawIcon(render::Canvas2D &canvas, int index, int depth) const;
  void drawMarker(render::Canvas2D &canvas) const;
  void drawScarf(render::Canvas2D &canvas) const;
  void drawHints(render::Canvas2D &canvas) const;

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
