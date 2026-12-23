#pragma once

#include "engine/scene/scene.h"
#include "game/scene/overworld/mountain_backdrop.h"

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

class FileSelectLayer;
class HiresSnow;
class MapService;
class ScreenFade;
class Snowfall;
struct ChapterData;
struct FileSelectSlot;

// 原版 Overworld：标题、主菜单、存档选择、章节选择共用同一个场景与山体相机。
class OverworldScene : public scene::Scene {
public:
  enum class StartStage {
    Title,
    ChapterSelect,
  };

private:
  enum class Stage {
    Title,
    Menu,
    FileSelect,
    ChapterSelect,
  };

  enum class NewGamePhase {
    None,
    CameraIdle,
    CameraZoom,
  };

  asset::AssetManager *assets = nullptr;
  MapService *maps = nullptr;
  MountainBackdrop backdrop;
  std::unique_ptr<effect::ScreenEffects> effects;
  std::unique_ptr<effect::ScreenEffects> foregroundEffects;
  HiresSnow *snow = nullptr;
  Snowfall *snowfall = nullptr;
  std::unique_ptr<ScreenFade> screenFade;

  FileSelectLayer *fileSelectLayer = nullptr;

  StartStage startStage = StartStage::ChapterSelect;
  Stage stage = Stage::ChapterSelect;
  NewGamePhase newGamePhase = NewGamePhase::None;
  float newGameTimer = 0.0f;
  int initialIndex = 0;
  bool transitioning = false;

  std::unique_ptr<scene::SceneLayer> createLogoLayer(bool animateEnter);
  std::unique_ptr<scene::SceneLayer> createMenuLayer();
  std::unique_ptr<scene::SceneLayer> createFileSelectLayer();
  std::unique_ptr<scene::SceneLayer> createChapterLayer();

  int findInitialIndex();
  bool isAreaUnlocked(int areaId);
  bool isMapAvailable(const std::string &mapKey) const;
  bool isFirstChapterCompleted();

  void showTitle();
  void showMenu();
  void onLogoConfirm();
  void showFileSelect();
  bool startGame(int slot, const FileSelectSlot &selection);
  bool beginChapterSelect();
  bool beginNewGame();
  void leaveFileSelectLeft();
  bool enterChapter(int index);
  bool requestGameScene(bool withIntroVignette);
  void onAreaSelected(int index);
  void onPanelOpened(int index);
  void onPanelClosed(int index);
  bool returnToTitle();
  void playUiSound(const char *path);
  void startBackgroundAudio();
  void stopBackgroundAudio();

public:
  explicit OverworldScene(StartStage startStage = StartStage::ChapterSelect);
  ~OverworldScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUnload() override;

  void onUpdate(const core::FrameInfo &frame) override;

  void present(const core::FrameInfo &frame) override;
};

} // namespace celeste::game
