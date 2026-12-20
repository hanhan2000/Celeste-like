#pragma once

#include "engine/audio/audio_types.h"
#include "engine/scene/scene.h"
#include "game/scene/title/title_backdrop.h"

#include <memory>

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

class TitleScene : public scene::Scene {
private:
  TitleBackdrop backdrop;
  asset::AssetManager *assets = nullptr;
  std::unique_ptr<effect::ScreenEffects> effects;
  HiresSnow *snow = nullptr;

  audio::AudioHandle musicHandle = audio::INVALID_AUDIO_HANDLE;
  audio::AudioHandle windHandle = audio::INVALID_AUDIO_HANDLE;

  std::unique_ptr<scene::SceneLayer> createLogoLayer(bool animateEnter = true);
  std::unique_ptr<scene::SceneLayer> createMenuLayer();

  void showLogo();
  void showMenu();
  void startGame();
  void playUiSound(const char *path);
  void fadeOutBackgroundAudio();

public:
  TitleScene();
  ~TitleScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUnload() override;

  void onUpdate(double dt) override;

  void present(const core::FrameInfo &frame, render::RenderViews &views) override;
};

} // namespace celeste::game
