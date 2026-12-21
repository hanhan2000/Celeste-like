#pragma once

#include "engine/core/frame_info.h"
#include "engine/cutscene/cutscene_player.h"
#include "engine/entity/entity.h"
#include "engine/entity/entity_tracker.h"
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
  render::RenderSpace screenSpace;
  physics::PhysicsSpace physicsSpace;

  entity::EntityTracker entityTracker;
  std::vector<std::unique_ptr<entity::Entity>> entities;
  std::unique_ptr<SceneLayerStack> layers;
  std::unique_ptr<cutscene::CutscenePlayer> cutscenePlayer;

  bool prepare(SceneContext &context) {
    this->context = &context;
    this->services.setParent(&context.getEngineServices());
    if (!this->services.initialize())
      return false;

    this->layers = std::make_unique<SceneLayerStack>(*this, context);
    this->cutscenePlayer =
        std::make_unique<cutscene::CutscenePlayer>(context.getInputRouter());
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
    this->entityTracker.track(*raw);
    static_cast<entity::Entity &>(*raw).bind(*this);

    return *raw;
  }

  virtual bool onLoad(SceneContext &context) = 0;

  virtual void onEnter() = 0;

  virtual void onExit() = 0;

  virtual void onUnload() {}

  void update(double dt) {
    this->cutscenePlayer->update(static_cast<float>(dt));
    this->onUpdate(dt);
    this->layers->update(dt);
  }

  virtual void onUpdate(double dt) = 0;

  virtual void postPhysics(double dt) { (void)dt; }

  virtual void present(const core::FrameInfo &frame,
                       render::RenderViews &views) = 0;

  render::RenderSpace &getRenderSpace() { return this->renderSpace; }
  const render::RenderSpace &getRenderSpace() const {
    return this->renderSpace;
  }

  render::RenderSpace &getScreenSpace() {
    if (this->context == nullptr ||
        !this->context->getPresentation().screen.has_value())
      return this->renderSpace;

    return this->screenSpace;
  }

  physics::PhysicsSpace &getPhysicsSpace() { return this->physicsSpace; }
  const physics::PhysicsSpace &getPhysicsSpace() const {
    return this->physicsSpace;
  }

  entity::EntityTracker &getTracker() { return this->entityTracker; }
  const entity::EntityTracker &getTracker() const {
    return this->entityTracker;
  }

  SceneLayerStack &getLayers() { return *this->layers; }

  bool playCutscene(std::unique_ptr<cutscene::Cutscene> cutscene) {
    return this->cutscenePlayer->play(std::move(cutscene));
  }

  void skipCutscene() { this->cutscenePlayer->skip(); }

  bool isCutscenePlaying() const { return this->cutscenePlayer->isPlaying(); }

  asset::AssetScope &getAssets() const { return this->context->getAssets(); }

protected:
  SceneContext &getContext() const { return *this->context; }

  void clearEntities() {
    this->entityTracker.clear();
    this->entities.clear();
  }

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }
};

} // namespace celeste::scene
