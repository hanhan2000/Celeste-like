#pragma once

#include <functional>

namespace celeste::game {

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

struct ChapterSelectIconVisual {
  float x = 0.0f;
  float y = 0.0f;
  float sizeEase = 0.0f;
  float leaveFromY = 0.0f;
};

} // namespace celeste::game
