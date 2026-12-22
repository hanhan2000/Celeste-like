#pragma once

#include "engine/audio/audio_types.h"
#include "engine/input/input_router.h"
#include "engine/scene/scene.h"
#include "game/render/mountain_backdrop.h"

#include <functional>
#include <memory>
#include <optional>

namespace celeste::asset {
class AssetManager;
}

namespace celeste::scene {
class SceneContext;
class SceneLayer;
}

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::game {

class HiresSnow;
class Snowfall;
class ScreenFade;
struct FileSelectSlot;

class TitleScene : public scene::Scene {
private:
  MountainBackdrop backdrop;
  asset::AssetManager *assets = nullptr;
  std::unique_ptr<effect::ScreenEffects> effects;
  std::unique_ptr<effect::ScreenEffects> foregroundEffects;
  HiresSnow *snow = nullptr;
  Snowfall *snowfall = nullptr;
  std::unique_ptr<ScreenFade> screenFade;
  std::optional<input::InputRouter::Lock> transitionInputLock;
  bool transitioning = false;

  audio::AudioHandle musicHandle = audio::INVALID_AUDIO_HANDLE;
  audio::AudioHandle windHandle = audio::INVALID_AUDIO_HANDLE;

  std::unique_ptr<scene::SceneLayer> createLogoLayer(bool animateEnter = true);
  std::unique_ptr<scene::SceneLayer> createMenuLayer();
  std::unique_ptr<scene::SceneLayer> createFileSelectLayer();

  void showLogo();
  void showMenu(float fadeOutSeconds, float fadeInSeconds);
  void showFileSelect();
  void returnToMenu();
  void transitionLayer(
      std::function<std::unique_ptr<scene::SceneLayer>()> factory,
      float fadeOutSeconds, float fadeInSeconds);
  void finishTransition();
  bool startGame(int slot, const FileSelectSlot &selection);
  void playUiSound(const char *path);
  void fadeOutBackgroundAudio();

public:
  TitleScene();
  ~TitleScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUnload() override;

  void onUpdate(const core::FrameInfo &frame) override;

  void present(const core::FrameInfo &frame) override;
};

} // namespace celeste::game
