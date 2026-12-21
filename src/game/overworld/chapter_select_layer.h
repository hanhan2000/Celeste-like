#pragma once

#include "engine/scene/scene_layer.h"

#include <functional>
#include <string>
#include <vector>

namespace celeste::render {
class BitmapFont;
class Subtexture;
} // namespace celeste::render

namespace celeste::scene {
class SceneLayerContext;
}

namespace celeste::game {

class TextureAtlas;
struct ChapterData;

struct ChapterPanelStats {
  int deaths = 0;
  double playTimeSeconds = 0.0;
  bool completed = false;
};

struct ChapterSelectCallbacks {
  std::function<bool(int)> isUnlocked;
  std::function<ChapterPanelStats(int)> getStats;
  std::function<void(int)> areaSelected;
  std::function<void(int)> panelOpened;
  std::function<void(int)> panelClosed;
  std::function<bool(int)> enterChapter;
  std::function<bool()> backToTitle;
  std::function<void(const char *)> playSound;
};

class ChapterSelectLayer : public scene::SceneLayer {
private:
  struct IconVisual {
    float x = 0.0f;
    float y = 0.0f;
    float sizeEase = 0.0f;
  };

  const std::vector<ChapterData> &chapters;
  ChapterSelectCallbacks callbacks;
  TextureAtlas *atlas = nullptr;
  render::BitmapFont *font = nullptr;
  render::BitmapFont *hintFont = nullptr;

  std::vector<IconVisual> icons;
  std::vector<bool> unlocked;
  int selectedIndex = 0;
  bool showingPanel = false;
  bool leaving = false;
  float panelEase = 0.0f;
  float inputDelay = 0.0f;
  float shakeTime = 0.0f;

  float idleX(int index) const;
  float idleY(int index) const;
  float panelX() const;
  float panelHeight(const ChapterPanelStats &stats) const;
  float shakeOffset() const;

  void changeSelection(int index);
  void handleLeft();
  void handleRight();
  void handleConfirm();
  void handleCancel();
  void openPanel();
  const ChapterData *selectedChapter() const;

  void drawPanel(render::Canvas2D &canvas) const;
  void drawIcon(render::Canvas2D &canvas, int index, int depth) const;
  void drawHints(render::Canvas2D &canvas) const;

public:
  ChapterSelectLayer(const std::vector<ChapterData> &chapters,
                     ChapterSelectCallbacks callbacks, int initialIndex);

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override;

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
