#pragma once

#include "engine/animation/wiggler.h"
#include "engine/ui/menu.h"
#include "engine/ui/screen.h"

#include <array>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

class BitmapFont;
class ScreenContext;
class Subtexture;
class TextureAtlas;

class MenuScreen : public Screen {
private:
  struct MenuAnimation {
    float selectionEase = 0.0f;
    Wiggler wiggle;
    Wiggler bigBounce;
    Wiggler rotate;
    bool confirmed = false;
  };

  enum class State {
    Hidden,
    Entering,
    Visible,
    Leaving,
  };

  State state = State::Hidden;
  float stateTime = 0.0f;

  TextureAtlas *atlas = nullptr;

  Menu menu;
  std::array<const Subtexture *, 4> icons{};
  BitmapFont *font = nullptr;
  std::vector<MenuAnimation> animations;

  float selectionFlashTime = 0.0f;
  bool selectionFlashAlternate = false;
  bool pendingConfirm = false;
  float confirmDelay = 0.0f;

  std::function<void()> enterHandler;
  std::function<void()> cancelHandler;
  std::function<void(const char *)> soundHandler;

  void configureAnimation(std::size_t index);
  void playSound(const char *path) const;

  void handleUp();
  void handleDown();
  void handleConfirm();
  void handleCancel();

  void moveSelection(int direction);
  void confirmSelection();
  void cancel();
  void animate(float frameDelta);

public:
  MenuScreen(std::function<void()> enterHandler,
             std::function<void()> cancelHandler,
             std::function<void(const char *)> soundHandler);
  ~MenuScreen() override;

  void addItem(std::string label, std::function<void()> onConfirm);

  bool onLoad(ScreenContext &context) override;
  void onEnter() override;
  void onExit() override;
  void update(double dt) override;
  void draw(Canvas2D &canvas) const override;
};
