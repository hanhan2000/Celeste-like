#pragma once

#include "engine/input/input_router.h"
#include "engine/scenes/scene.h"
#include "engine/scenes/scene_context.h"

#include <functional>
#include <memory>
#include <optional>

class Engine;

using SceneFactory = std::function<std::unique_ptr<Scene>()>;

struct SceneTransitionSpec {
  float fadeOutSeconds = 0.3f;
  float fadeInSeconds = 0.3f;
};

class SceneManager {
private:
  struct SceneInstance {
    std::unique_ptr<AssetScope> assets;
    std::unique_ptr<InputContext> input;
    std::unique_ptr<SceneContext> context;
    std::unique_ptr<Scene> scene;
  };

  enum class Phase {
    Idle,
    FadingOut,
    FadingIn,
  };

  Engine &engine;

  std::unique_ptr<SceneInstance> current;
  SceneFactory pendingFactory;
  SceneTransitionSpec transition;

  Phase phase = Phase::Idle;
  float phaseTime = 0.0f;
  float fadeAlpha = 0.0f;

  std::optional<InputRouter::Lock> inputLock;

  std::unique_ptr<SceneInstance> createInstance(
      const SceneFactory &factory);
  void releaseCurrent();
  bool applyPresentation(Scene &scene);
  void activate(std::unique_ptr<SceneInstance> instance);

public:
  explicit SceneManager(Engine &engine);
  ~SceneManager();

  SceneManager(const SceneManager &) = delete;
  SceneManager &operator=(const SceneManager &) = delete;

  bool start(SceneFactory factory);

  void stop();

  bool requestChange(SceneFactory factory,
                     SceneTransitionSpec transition = {});

  void update(float frameDelta);

  Scene *getActiveScene() const;
  float getSceneFadeAlpha() const { return this->fadeAlpha; }
  bool isTransitioning() const { return this->phase != Phase::Idle; }
};
