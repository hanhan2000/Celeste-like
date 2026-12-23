#include "engine/entity/entity.h"

#include "engine/scene/scene.h"

#include <utility>

namespace celeste::entity {

script::TaskHandle Entity::startTask(script::Task task) {
  if (this->scene == nullptr) {
    task.cancel();
    return {};
  }

  return this->tasks.start(this->scene->getTaskRunner(), std::move(task));
}

void Entity::cancelTasks() { this->tasks.cancelAll(); }

} // namespace celeste::entity
