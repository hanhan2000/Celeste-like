#pragma once

#include "engine/audio/audio_types.h"
#include "engine/scenes/scene.h"
#include "engine/ui/menu.h"

class BitmapFont;
class Subtexture;

class TitleScene : public Scene {
private:
  Menu menu;

  const Subtexture *logo = nullptr;
  BitmapFont *menuFont = nullptr;

  // 标题画面与主菜单目前合并在同一个 Scene，BGM 生命周期跟随 TitleScene；
  // 后续拆成多个菜单场景时，再上移到引擎级的音乐服务。
  AudioHandle musicHandle = INVALID_AUDIO_HANDLE;

public:
  TitleScene();

  ViewportConfig getViewportConfig() const override;

  void open() override;

  void update(double dt) override;

  void present(const RenderFrame &frame) override;

  void render(Paint &paint) override;
};
