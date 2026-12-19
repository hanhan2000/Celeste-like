#pragma once

#include "engine/scenes/scene.h"
#include "engine/ui/menu.h"

class BitmapFont;
class Subtexture;

class TitleScene : public Scene {
private:
  Menu menu;

  const Subtexture *logo = nullptr;
  BitmapFont *menuFont = nullptr;

public:
  TitleScene();

  ViewportConfig getViewportConfig() const override;

  void open() override;

  void update(double dt) override;

  void present(const RenderFrame &frame) override;

  void render(Paint &paint) override;
};
