#pragma once

#include "engine/audio/audio_types.h"
#include "engine/scene/scene.h"
#include "game/overworld/chapter_catalog.h"
#include "game/render/mountain_backdrop.h"

#include <functional>
#include <memory>
#include <string>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::scene {
class SceneLayer;
}

namespace celeste::game {

class HiresSnow;
class ScreenFade;

// 原版 Overworld 的选关山地图：3D 山体 + 章节图标 + 章节面板。
class OverworldScene : public scene::Scene {
private:
  asset::AssetManager *assets = nullptr;
  ChapterCatalog chapters;
  MountainBackdrop backdrop;
  std::unique_ptr<effect::ScreenEffects> foregroundEffects;
  HiresSnow *snow = nullptr;
  std::unique_ptr<ScreenFade> screenFade;

  audio::AudioHandle musicHandle = audio::INVALID_AUDIO_HANDLE;
  audio::AudioHandle ambienceHandle = audio::INVALID_AUDIO_HANDLE;

  int initialIndex = 0;
  bool transitioning = false;

  std::unique_ptr<scene::SceneLayer> createChapterLayer();
  int findInitialIndex();
  bool isAreaUnlocked(int areaId);
  bool isMapAvailable(const std::string &mapKey) const;
  void onAreaSelected(int index);
  void onPanelOpened(int index);
  void onPanelClosed(int index);
  bool enterChapter(int index);
  bool returnToTitle();
  void playUiSound(const char *path);
  void fadeOutBackgroundAudio();

public:
  OverworldScene();
  ~OverworldScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUnload() override;

  void onUpdate(double dt) override;

  void present(const core::FrameInfo &frame) override;
};

} // namespace celeste::game
