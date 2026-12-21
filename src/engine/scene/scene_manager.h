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

  std::unique_ptr<SceneInstance>
  createInstance(const SceneFactory &factory);
  void destroyInstance(std::unique_ptr<SceneInstance> instance);
  void activate(std::unique_ptr<SceneInstance> instance);

public:
  explicit SceneManager(Engine &engine);
  ~SceneManager();

  SceneManager(const SceneManager &) = delete;
  SceneManager &operator=(const SceneManager &) = delete;

  bool start(SceneFactory factory);

  void stop();

  // 创建并加载下一个场景；成功后当前场景停止推进和接收输入，等待 commit。
  bool requestChange(SceneFactory factory);

  // 仅在场景回调之外调用，完成待处理场景切换。
  void commit();

  // 推进活跃场景一个固定步。
  void step(double dt);

  // 构建完整渲染帧。
  void buildFrame(const core::FrameInfo &frame,
                  render::RenderFramePacket &packet);

  Scene *getActiveScene() const;
};

} // namespace celeste::scene
