#pragma once

#include "engine/animation/wiggler.h"
#include "engine/scene/scene_layer.h"
#include "engine/ui/menu.h"

#include <functional>
#include <vector>

namespace celeste::render {
class BitmapFont;
} // namespace celeste::render

namespace celeste::scene {
class SceneLayerContext;
class SceneLayerStack;
} // namespace celeste::scene

namespace celeste::game {

enum class PauseAction {
  Resume,
  Retry,
  ReturnToMap,
};

class PauseMenuLayer final : public scene::SceneLayer {
public:
  using ActionHandler = std::function<void(PauseAction)>;
  using SoundHandler = std::function<void(const char *path)>;

private:
  enum class State {
    Visible,
    Leaving,
  };

  State state = State::Visible;
  float backgroundFade = 0.0f;
  float flashTime = 0.0f;
  bool flashAlternate = false;
  bool finished = false;

  scene::SceneLayerStack *stack = nullptr;
  render::BitmapFont *font = nullptr;
  ui::Menu menu;
  std::vector<animation::Wiggler> wigglers;
  ActionHandler onAction;
  SoundHandler onSound;
  PauseAction pendingAction = PauseAction::Resume;

  void playSound(const char *path) const;
  void moveSelection(int direction);
  void close(PauseAction action);

public:
  PauseMenuLayer(ActionHandler onAction, SoundHandler onSound);

  bool onLoad(scene::SceneLayerContext &context) override;
  void onEnter() override;
  void update(double dt) override;
  void draw(render::Canvas2D &canvas) const override;
};

} // namespace celeste::game
