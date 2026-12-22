#pragma once

#include "engine/scene/scene.h"
#include "engine/scene/scene_context.h"

#include <functional>
#include <memory>

namespace celeste {
class Engine;
}

namespace celeste::scene {

using SceneFactory = std::function<std::unique_ptr<Scene>()>;

class SceneManager {
private:
  struct SceneInstance {
    std::unique_ptr<asset::AssetScope> assets;
    std::unique_ptr<input::InputContext> input;
    std::unique_ptr<SceneContext> context;
    std::unique_ptr<Scene> scene;
    bool active = false;
  };

  Engine &engine;

  std::unique_ptr<SceneInstance> current;
  std::unique_ptr<SceneInstance> pending;
  bool preparing = false;
  bool paused = false;

  std::unique_ptr<SceneInstance> createInstance(const SceneFactory &factory);
  void destroyInstance(std::unique_ptr<SceneInstance> instance);
  void activate(std::unique_ptr<SceneInstance> instance);

public:
  explicit SceneManager(Engine &engine);
  ~SceneManager();

  SceneManager(const SceneManager &) = delete;
  SceneManager &operator=(const SceneManager &) = delete;

  bool start(SceneFactory factory);

  void stop();

  bool requestChange(SceneFactory factory);

  void commit();

  void updateFixed(double fixedDt);

  void updateFrame(const core::FrameInfo &frame);

  void setPaused(bool value);

  bool isPaused() const;

  void buildFrame(const core::FrameInfo &frame,
                  render::RenderFramePacket &packet);

  Scene *getActiveScene() const;
};

} // namespace celeste::scene
