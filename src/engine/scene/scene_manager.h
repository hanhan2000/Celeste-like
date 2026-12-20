#pragma once

#include "engine/input/input_router.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_transition.h"

#include <functional>
#include <memory>
#include <optional>

namespace celeste {
class Engine;
}

namespace celeste::scene {

class FadeTransition;

using SceneFactory = std::function<std::unique_ptr<Scene>()>;

class SceneManager {
private:
  struct SceneInstance {
    render::RenderPresentation presentation;
    std::unique_ptr<asset::AssetScope> assets;
    std::unique_ptr<input::InputContext> input;
    std::unique_ptr<SceneContext> context;
    std::unique_ptr<Scene> scene;
    bool active = false;
  };

  enum class Phase {
    Idle,
    FadingOut,
    FadingIn,
  };

  Engine &engine;

  std::unique_ptr<SceneInstance> current;
  SceneFactory pendingFactory;
  std::optional<render::RenderPresentation> pendingPresentation;
  SceneTransitionSpec transitionSpec;

  Phase phase = Phase::Idle;

  std::optional<input::InputRouter::Lock> inputLock;

  render::RenderSpace frameOverlaySpace;
  std::unique_ptr<FadeTransition> fade;

  std::unique_ptr<SceneInstance>
  createInstance(const SceneFactory &factory,
                 const render::RenderPresentation &presentation);
  void destroyInstance(std::unique_ptr<SceneInstance> instance);
  void activate(std::unique_ptr<SceneInstance> instance);

public:
  explicit SceneManager(Engine &engine);
  ~SceneManager();

  SceneManager(const SceneManager &) = delete;
  SceneManager &operator=(const SceneManager &) = delete;

  bool start(const render::RenderPresentation &presentation, SceneFactory factory);

  void stop();

  bool requestChange(const render::RenderPresentation &presentation,
                     SceneFactory factory, SceneTransitionSpec transition = {});

  void update(float frameDelta);

  Scene *getActiveScene() const;
  render::RenderSpace &getFrameOverlaySpace() { return this->frameOverlaySpace; }
};

} // namespace celeste::scene
