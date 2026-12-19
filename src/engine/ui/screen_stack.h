#pragma once

#include "engine/input/input_router.h"
#include "engine/ui/screen.h"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

class AssetManager;
class AssetScope;
class Canvas2D;
class InputContext;
class Scene;
class SceneContext;
class ScreenContext;
class ScreenStackCanvasItem;
class ScreenTransitionOverlay;

using ScreenFactory = std::function<std::unique_ptr<Screen>()>;

struct ScreenTransitionSpec {
  float fadeOutSeconds = 0.3f;
  float fadeInSeconds = 0.3f;
};

class ScreenStack {
private:
  friend class ScreenStackCanvasItem;

  struct ScreenInstance {
    std::unique_ptr<AssetScope> assets;
    std::unique_ptr<InputContext> input;
    std::unique_ptr<ScreenContext> context;
    std::unique_ptr<Screen> screen;
  };

  enum class Phase {
    Idle,
    FadingOut,
    FadingIn,
  };

  enum class PendingOperation {
    None,
    Replace,
    Push,
    Pop,
  };

  Scene &scene;
  InputRouter &inputRouter;
  AssetManager &assetManager;

  std::vector<std::unique_ptr<ScreenInstance>> screens;
  std::unique_ptr<ScreenStackCanvasItem> canvasItem;
  std::unique_ptr<ScreenTransitionOverlay> fade;

  ScreenFactory pendingFactory;
  ScreenTransitionSpec transition;
  PendingOperation pendingOperation = PendingOperation::None;
  bool pendingModal = true;

  Phase phase = Phase::Idle;
  float phaseTime = 0.0f;
  std::optional<InputRouter::Lock> inputLock;

  std::unique_ptr<ScreenInstance> createInstance(
      const ScreenFactory &factory);
  void removeTopScreen();
  void activate(std::unique_ptr<ScreenInstance> instance, bool modal = true);
  void draw(Canvas2D &canvas) const;

public:
  ScreenStack(Scene &scene, SceneContext &context);
  ~ScreenStack();

  ScreenStack(const ScreenStack &) = delete;
  ScreenStack &operator=(const ScreenStack &) = delete;

  bool push(ScreenFactory factory,
            ScreenTransitionSpec transition = ScreenTransitionSpec{0.0f,
                                                                    0.0f},
            bool modal = true);

  bool replace(ScreenFactory factory,
               ScreenTransitionSpec transition = {});

  bool pop(ScreenTransitionSpec transition = {});

  void update(double dt);

  bool isTransitioning() const { return this->phase != Phase::Idle; }

  Screen *getTopScreen() const;
};
