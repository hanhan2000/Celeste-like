#pragma once

#include "engine/core/viewport.h"
#include "engine/entity/entity.h"
#include "engine/physics/physics_space.h"
#include "engine/render/render_frame.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/render_space.h"
#include "engine/service/service_host.h"

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

class Engine;

class Scene {
private:
  Engine *engine = nullptr;

  ServiceHost services;

  RenderSpace renderSpace;
  PhysicsSpace physicsSpace;

  std::vector<std::unique_ptr<Entity2D>> entities;

public:
  Scene() = default;
  virtual ~Scene() = default;

  Scene(const Scene &) = delete;
  Scene &operator=(const Scene &) = delete;

  bool initializeServices() { return this->services.initialize(); }

  Engine &getEngine() const { return *this->engine; }

  template <typename T> T *getService() { return this->services.get<T>(); }

  template <typename T, typename... Args> T &createEntity(Args &&...args) {
    static_assert(std::is_base_of_v<Entity2D, T>);

    auto entity = std::make_unique<T>(std::forward<Args>(args)...);
    T *raw = entity.get();

    raw->scene = this;
    raw->attach(this->renderSpace);
    this->entities.push_back(std::move(entity));
    raw->onAttach();

    return *raw;
  }

  virtual ViewportConfig getViewportConfig() const = 0;

  virtual RenderPipelineType getRenderPipelineType() const {
    return RenderPipelineType::Forward3D;
  }

  virtual void open() = 0;

  virtual void update(double dt) = 0;

  virtual void postPhysics(double dt) { (void)dt; }

  virtual void present(const RenderFrame &frame) = 0;

  RenderSpace &getRenderSpace() { return this->renderSpace; }
  const RenderSpace &getRenderSpace() const { return this->renderSpace; }

  PhysicsSpace &getPhysicsSpace() { return this->physicsSpace; }
  const PhysicsSpace &getPhysicsSpace() const { return this->physicsSpace; }

protected:
  void clearEntities() { this->entities.clear(); }

  template <typename T, typename... Args> T &addService(Args &&...args) {
    return this->services.add<T>(std::forward<Args>(args)...);
  }

private:
  friend class Engine;
};
