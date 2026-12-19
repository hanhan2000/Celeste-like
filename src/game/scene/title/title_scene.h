#pragma once

#include "engine/audio/audio_types.h"
#include "engine/scenes/scene.h"
#include "engine/ui/screen_stack.h"
#include "game/scene/title/title_backdrop.h"

#include <memory>

class AssetManager;
class SceneContext;
class Screen;

class TitleScene : public Scene {
private:
  TitleBackdrop backdrop;
  AssetManager *assets = nullptr;
  std::unique_ptr<ScreenStack> screens;

  AudioHandle musicHandle = INVALID_AUDIO_HANDLE;

  std::unique_ptr<Screen> createLogoScreen();
  std::unique_ptr<Screen> createMenuScreen();

  void showLogo();
  void showMenu();
  void startGame();
  void playUiSound(const char *path);

public:
  TitleScene();
  ~TitleScene() override;

  ViewportConfig getViewportConfig() const override;

  RenderPipelineType getRenderPipelineType() const override {
    return RenderPipelineType::Forward3D;
  }

  bool onLoad(SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUnload() override;

  void update(double dt) override;

  void present(const RenderFrame &frame) override;
};
