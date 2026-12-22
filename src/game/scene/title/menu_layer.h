#pragma once

#include "engine/animation/wiggler.h"
#include "engine/scene/scene_layer.h"
#include "engine/ui/menu.h"

#include <array>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace celeste::render {
class BitmapFont;
class Subtexture;
} // namespace celeste::render

namespace celeste::scene {
class SceneLayerContext;
}

namespace celeste::game {

class TextureAtlas;

class MenuLayer : public scene::SceneLayer {
private:
  struct MenuAnimation {
    float selectionEase = 0.0f;
    animation::Wiggler wiggle;
    animation::Wiggler bigBounce;
    animation::Wiggler rotate;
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

  ui::Menu menu;
  std::array<const render::Subtexture *, 4> icons{};
  render::BitmapFont *font = nullptr;
  std::vector<MenuAnimation> animations;

  float selectionFlashTime = 0.0f;
  bool selectionFlashAlternate = false;
  bool pendingConfirm = false;
  float confirmDelay = 0.0f;

  std::function<void()> enterHandler;
  std::function<void()> cancelHandler;
  std::function<void(const char *)> soundHandler;
  std::function<void()> leaveHandler;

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
  MenuLayer(std::function<void()> enterHandler,
            std::function<void()> cancelHandler,
            std::function<void(const char *)> soundHandler);
  ~MenuLayer() override;

  void addItem(std::string label, std::function<void()> onConfirm);

  bool onLoad(scene::SceneLayerContext &context) override;

  void onEnter() override;

  void update(double dt) override;

  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
