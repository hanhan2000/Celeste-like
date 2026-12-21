#pragma once

namespace celeste::scene {
class Scene;
}

namespace celeste::entity {

class Entity {
private:
  friend class scene::Scene;

protected:
  scene::Scene *scene = nullptr;

  virtual void bind(scene::Scene &scene) = 0;

public:
  virtual ~Entity() = default;

  Entity() = default;
  Entity(const Entity &) = delete;
  Entity &operator=(const Entity &) = delete;

  virtual void onAttach() {}

  virtual void onDetach() {}

  scene::Scene *getScene() const { return this->scene; }
};

} // namespace celeste::entity
