#pragma once

#include "engine/animation/wiggler.h"
#include "engine/audio/audio_types.h"
#include "engine/scene/scene.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace celeste::audio {
class AudioClip;
}

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::render {
class BitmapFont;
class Canvas2D;
class CanvasItem;
}

namespace celeste::game {

// 原版 IntroVignette：从开头进入序章前播放的 “Just breathe.” 过场。
class IntroVignetteScene : public scene::Scene {
private:
  class Backdrop;
  class Overlay;

  struct UiSounds {
    audio::AudioClip *pause = nullptr;
    audio::AudioClip *unpause = nullptr;
    audio::AudioClip *rollUp = nullptr;
    audio::AudioClip *rollDown = nullptr;
    audio::AudioClip *select = nullptr;
  };

  render::BitmapFont *font = nullptr;
  render::BitmapFont *menuFont = nullptr;
  audio::AudioClip *sfxClip = nullptr;
  UiSounds uiSounds;
  std::unique_ptr<effect::ScreenEffects> effects;
  std::unique_ptr<Backdrop> backdrop;
  std::unique_ptr<Overlay> overlay;
  audio::AudioHandle sfxHandle = audio::INVALID_AUDIO_HANDLE;

  std::vector<std::string> lines;
  std::vector<std::size_t> pageCharacterCounts;

  animation::Wiggler selectionWiggle;
  float timer = 0.0f;
  float menuTime = 0.0f;
  float pauseFade = 0.0f;
  float backgroundFade = 0.0f;
  float wipeElapsed = 0.0f;
  int menuSelection = 0;
  bool menuOpen = false;
  bool exiting = false;
  bool wipeToGame = false;

  void drawOverlay(render::Canvas2D &canvas) const;
  void drawText(render::Canvas2D &canvas) const;
  void drawMenu(render::Canvas2D &canvas) const;
  void drawWipe(render::Canvas2D &canvas) const;

  void openMenu();
  void closeMenu();
  void handleUp();
  void handleDown();
  void handleConfirm();
  void handleCancel();
  void startGame();
  void quitToOverworld();
  void beginExit(bool toGame);
  void requestScene(bool toGame);
  void startSound();
  void stopSound();
  void playSound(audio::AudioClip *clip);
  float wipeAlpha() const;

public:
  IntroVignetteScene();
  ~IntroVignetteScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUnload() override;

  void onUpdate(const core::FrameInfo &frame) override;

  void present(const core::FrameInfo &frame) override;
};

} // namespace celeste::game
