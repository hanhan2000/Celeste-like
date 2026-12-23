#pragma once

#include "engine/core/frame_info.h"
#include "engine/entity/entity.h"
#include "engine/entity/entity_tracker.h"
#include "engine/physics/physics_space.h"
#include "engine/script/task_runner.h"
#include "engine/render/canvas_layer.h"
#include "engine/render/render_frame.h"
#include "engine/render/render_layer.h"
#include "engine/render/render_world.h"
#include "engine/scene/process_mode.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_layer_stack.h"
#include "engine/service/service_host.h"

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::scene {

class SceneManager;

class Scene {
private:
  friend class SceneManager;

  SceneContext *context = nullptr;

  service::ServiceHost services;
  script::TaskRunner taskRunner;

  render::RenderWorld renderWorld;
  std::vector<std::unique_ptr<render::RenderLayer>> renderLayers;
  int defaultRenderLayer = 0;
  render::CanvasLayer uiLayer;
  std::vector<render::WorldView> views;

  physics::PhysicsSpace physicsSpace;

  entity::EntityTracker entityTracker;
  std::vector<std::unique_ptr<entity::Entity>> entities;
  std::unique_ptr<SceneLayerStack> layers;
  ProcessMode processMode = ProcessMode::Pausable;

  ProcessMode resolveProcessMode(ProcessMode mode) const;

  bool prepare(SceneContext &context) {
    this->context = &context;
    this->services.setParent(&context.getEngineServices());
    return this->services.initialize();
  }

public:
  explicit Scene(render::ViewportConfig uiViewport, int uiLayoutView = 0);

  virtual ~Scene();

  Scene(const Scene &) = delete;
  Scene &operator=(const Scene &) = delete;

  template <typename T> T *getService() { return this->services.get<T>(); }

  script::TaskRunner &getTaskRunner() { return this->taskRunner; }

  script::TaskHandle startTask(script::Task task) {
    return this->taskRunner.start(std::move(task));
  }

  template <typename T, typename... Args> T &createEntity(Args &&...args) {
    static_assert(std::is_base_of_v<entity::Entity, T>);

    auto entity = std::make_unique<T>(std::forward<Args>(args)...);
    T *raw = entity.get();

    this->entities.push_back(std::move(entity));
    this->entityTracker.track(*raw);
    static_cast<entity::Entity &>(*raw).bind(*this);

    return *raw;
  }

  void destroyEntity(entity::Entity &entity) {
    for (auto it = this->entities.begin(); it != this->entities.end(); ++it) {
      if (it->get() != &entity)
        continue;

      entity.cancelTasks();
      entity.onDetach();
      this->entityTracker.untrack(entity);
      this->entities.erase(it);
      return;
    }
  }

  template <typename T> std::vector<T *> getEntities() const {
    return this->entityTracker.getEntities<T>();
  }

  template <typename T> T *findFirst() const {
    return this->entityTracker.getEntity<T>();
  }

  virtual bool onLoad(SceneContext &context) = 0;

  virtual void onEnter() = 0;

  virtual void onExit() = 0;

  virtual void onUnload() {}

  // 每渲染帧的执行顺序：固定模拟 0..N 次 -> 帧更新 -> 渲染
  void updateFixed(double fixedDt);
  void updateFrame(const core::FrameInfo &frame);

  virtual void onFixedUpdate(double) {}

  virtual void onPostFixedUpdate(double) {}

  virtual void onUpdate(const core::FrameInfo &) {}

  virtual void present(const core::FrameInfo &frame) = 0;

  void buildFrame(const core::FrameInfo &frame,
                  render::RenderFramePacket &packet);

private:
  void extractFrame(render::RenderFramePacket &packet) const;

public:
  render::RenderWorld &getRenderWorld() { return this->renderWorld; }
  const render::RenderWorld &getRenderWorld() const {
    return this->renderWorld;
  }

  int addRenderLayer();

  render::RenderLayer &getRenderLayer(int index);
  const render::RenderLayer &getRenderLayer(int index) const;

  void setDefaultRenderLayer(int index);

  render::CanvasSpace &getCanvasSpace();
  const render::CanvasSpace &getCanvasSpace() const;

  render::CanvasLayer &getUiLayer() { return this->uiLayer; }
  const render::CanvasLayer &getUiLayer() const { return this->uiLayer; }

  std::vector<render::WorldView> &getViews() { return this->views; }
  const std::vector<render::WorldView> &getViews() const { return this->views; }

  physics::PhysicsSpace &getPhysicsSpace() { return this->physicsSpace; }
  const physics::PhysicsSpace &getPhysicsSpace() const {
    return this->physicsSpace;
  }

  SceneLayerStack &getLayers();

  void setProcessMode(ProcessMode mode) { this->processMode = mode; }

  ProcessMode getProcessMode() const { return this->processMode; }

  asset::AssetScope &getAssets() const { return this->context->getAssets(); }

protected:
  SceneContext &getContext() const { return *this->context; }

  render::WorldView &addView(render::WorldView view) {
    this->views.push_back(std::move(view));
    return this->views.back();
  }

  void clearEntities() {
    for (auto &entity : this->entities)
      entity->cancelTasks();

    this->entityTracker.clear();
    this->entities.clear();
  }

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};

} // namespace celeste::scene
