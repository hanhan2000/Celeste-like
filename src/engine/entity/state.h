#pragma once

#include <algorithm>
#include <memory>
#include <utility>

namespace celeste::entity {

template <typename Entity> class EntityState {
public:
  virtual ~EntityState() = default;

  virtual void enter(Entity &entity) {}

  virtual std::unique_ptr<EntityState<Entity>> update(Entity &entity,
                                                      float dt) = 0;

  virtual void exit(Entity &entity) {}
};

template <typename Entity> class EntityStateMachine {
private:
  std::unique_ptr<EntityState<Entity>> current;

  void transition(Entity &entity, std::unique_ptr<EntityState<Entity>> next) {
    if (next == nullptr)
      return;

    if (this->current != nullptr)
      this->current->exit(entity);

    this->current = std::move(next);
    this->current->enter(entity);
  }

public:
  void change(Entity &entity, std::unique_ptr<EntityState<Entity>> next) {
    this->transition(entity, std::move(next));
  }

  void update(Entity &entity, float dt) {
    if (this->current == nullptr)
      return;

    std::unique_ptr<EntityState<Entity>> next =
        this->current->update(entity, dt);

    if (next == nullptr)
      return;

    this->transition(entity, std::move(next));
  }
};

} // namespace celeste::entity
