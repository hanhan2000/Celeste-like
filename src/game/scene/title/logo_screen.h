#pragma once

#include "engine/ui/screen.h"

#include <functional>

class BitmapFont;
class ScreenContext;
class Subtexture;
class TextureAtlas;

class LogoScreen : public Screen {
private:
  enum class State {
    Hidden,
    Entering,
    Visible,
    Leaving,
  };

  State state = State::Hidden;
  float stateTime = 0.0f;
  float time = 0.0f;

  TextureAtlas *atlas = nullptr;

  const Subtexture *logo = nullptr;
  const Subtexture *wordmark = nullptr;
  const Subtexture *confirmKey = nullptr;
  BitmapFont *versionFont = nullptr;

  std::function<void()> enterHandler;
  std::function<void()> confirmHandler;
  std::function<void(const char *)> soundHandler;

  void handleConfirm();
  void drawReflection(Canvas2D &canvas, float logoScale, float alpha) const;

public:
  LogoScreen(std::function<void()> enterHandler,
             std::function<void()> confirmHandler,
             std::function<void(const char *)> soundHandler);
  ~LogoScreen() override;

  bool onLoad(ScreenContext &context) override;
  void onEnter() override;
  void onExit() override;
  void update(double dt) override;
  void draw(Canvas2D &canvas) const override;
};
