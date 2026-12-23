#pragma once

#include "game/map/chapter_catalog.h"
#include "game/scene/overworld/chapter_select/chapter_select_types.h"

#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::render {
class BitmapFont;
class Canvas2D;
class Texture;
} // namespace celeste::render

namespace celeste::game {

class TextureAtlas;

struct ChapterSelectViewState {
  const std::vector<ChapterData> &chapters;
  const std::vector<ChapterSelectIconVisual> &icons;
  const std::vector<bool> &unlocked;
  const ChapterSelectCallbacks &callbacks;
  int selectedIndex;
  bool showingPanel;
  bool leaving;
  bool exitIcons;
  bool markerHidden;
  float panelEase;
  float flipEase;
  float scarfEase;
  float time;
  float markerTime;
  float newWiggleTimer;
  float shakeTime;
  float enterTime;
  float leaveTime;
};

class ChapterSelectView {
private:
  TextureAtlas *atlas = nullptr;
  render::BitmapFont *font = nullptr;
  render::BitmapFont *hintFont = nullptr;
  render::Texture *markerBackpackTexture = nullptr;
  render::Texture *markerNoBackpackTexture = nullptr;

  void drawPanel(render::Canvas2D &canvas,
                 const ChapterSelectViewState &state) const;
  void drawIcon(render::Canvas2D &canvas, const ChapterSelectViewState &state,
                int index, int depth) const;
  void drawMarker(render::Canvas2D &canvas,
                  const ChapterSelectViewState &state) const;
  void drawScarf(render::Canvas2D &canvas,
                 const ChapterSelectViewState &state) const;
  void drawHints(render::Canvas2D &canvas,
                 const ChapterSelectViewState &state) const;

public:
  bool load(asset::AssetScope &assets);
  void draw(render::Canvas2D &canvas,
            const ChapterSelectViewState &state) const;
};

} // namespace celeste::game
