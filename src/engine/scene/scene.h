#pragma once

#include "engine/core/frame_info.h"
#include "engine/entity/entity.h"
#include "engine/physics/physics_space.h"
#include "engine/render/render_space.h"
#include "engine/render/render_view.h"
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

  render::RenderSpace renderSpace;
  physics::PhysicsSpace physicsSpace;

  std::vector<std::unique_ptr<entity::Entity>> entities;
  std::unique_ptr<SceneLayerStack> layers;

  bool prepare(SceneContext &context) {
    this->context = &context;
    this->services.setParent(&context.getEngineServices());
    if (!this->services.initialize())
      return false;

    this->layers = std::make_unique<SceneLayerStack>(*this, context);
    return true;
  }

public:
  Scene() = default;
  virtual ~Scene() = default;

  Scene(const Scene &) = delete;
  Scene &operator=(const Scene &) = delete;

  template <typename T> T *getService() { return this->services.get<T>(); }

  template <typename T, typename... Args> T &createEntity(Args &&...args) {
    static_assert(std::is_base_of_v<entity::Entity, T>);

    auto entity = std::make_unique<T>(std::forward<Args>(args)...);
    T *raw = entity.get();

    this->entities.push_back(std::move(entity));
    static_cast<entity::Entity &>(*raw).bind(*this);

    return *raw;
  }

  virtual bool onLoad(SceneContext &context) = 0;

  virtual void onEnter() = 0;

  virtual void onExit() = 0;

  virtual void onUnload() {}

  void update(double dt) {
    this->onUpdate(dt);
    this->layers->update(dt);
  }

  virtual void onUpdate(double dt) = 0;

  virtual void postPhysics(double dt) { (void)dt; }

  virtual void present(const core::FrameInfo &frame, render::RenderViews &views) = 0;

  render::RenderSpace &getRenderSpace() { return this->renderSpace; }
  const render::RenderSpace &getRenderSpace() const { return this->renderSpace; }

  physics::PhysicsSpace &getPhysicsSpace() { return this->physicsSpace; }
  const physics::PhysicsSpace &getPhysicsSpace() const { return this->physicsSpace; }

  SceneLayerStack &getLayers() { return *this->layers; }

  asset::AssetScope &getAssets() const { return this->context->getAssets(); }

protected:
  SceneContext &getContext() const { return *this->context; }

  void clearEntities() { this->entities.clear(); }

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};

} // namespace celeste::scene
