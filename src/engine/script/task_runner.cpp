#include "engine/script/task_runner.h"

#include <algorithm>
#include <utility>

namespace celeste::script {

TaskHandle TaskRunner::start(Task task) {
  if (task.isDone())
    return {};

  const std::uint64_t id = this->nextId++;
  if (!task.update(0.0f))
    this->tasks.push_back(Entry{id, std::move(task), false});
  return TaskHandle(*this, id);
}

void TaskRunner::updateFixed(float dt) {
  this->updatePhase(TaskPhase::Fixed, dt);
}

void TaskRunner::updateFrame(float dt) {
  this->updatePhase(TaskPhase::Frame, dt);
}

bool TaskRunner::isDone(std::uint64_t id) const {
  for (const Entry &entry : this->tasks) {
    if (entry.id == id)
      return entry.cancelled || entry.task.isDone();
  }

  return true;
}

void TaskRunner::cancel(std::uint64_t id) {
  for (Entry &entry : this->tasks) {
    if (entry.id != id)
      continue;

    entry.cancelled = true;
    if (&entry != this->current)
      entry.task.cancel();
    return;
  }
}

void TaskRunner::updatePhase(TaskPhase phase, float dt) {
  const std::size_t count = this->tasks.size();
  for (std::size_t i = 0; i < count; ++i) {
    Entry &entry = this->tasks[i];
    if (entry.cancelled || entry.task.isDone())
      continue;
    if (entry.task.getPhase() != phase)
      continue;

    this->current = &entry;
    entry.task.update(dt);
    this->current = nullptr;

    if (entry.cancelled)
      entry.task.cancel();
  }

  this->tasks.erase(
      std::remove_if(this->tasks.begin(), this->tasks.end(),
                     [](const Entry &entry) {
                       return entry.cancelled || entry.task.isDone();
                     }),
      this->tasks.end());
}

void TaskRunner::clear() {
  this->tasks.clear();
  this->current = nullptr;
}

} // namespace celeste::script
