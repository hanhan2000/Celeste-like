#pragma once

#include "engine/script/task.h"

#include <cstdint>
#include <deque>
#include <utility>
#include <vector>

namespace celeste::script {

class TaskRunner;

class TaskHandle {
  friend class TaskRunner;

private:
  TaskRunner *runner = nullptr;
  std::uint64_t id = 0;

  TaskHandle(TaskRunner &runner, std::uint64_t id)
      : runner(&runner), id(id) {}

public:
  TaskHandle() = default;

  bool isValid() const { return this->runner != nullptr && this->id != 0; }
  bool isDone() const;
  void cancel() const;
};

class TaskScope {
private:
  std::vector<TaskHandle> handles;

public:
  TaskScope() = default;
  ~TaskScope() { this->cancelAll(); }

  TaskScope(const TaskScope &) = delete;
  TaskScope &operator=(const TaskScope &) = delete;

  TaskScope(TaskScope &&other) noexcept
      : handles(std::move(other.handles)) {}

  TaskScope &operator=(TaskScope &&other) noexcept {
    if (this == &other)
      return *this;

    this->cancelAll();
    this->handles = std::move(other.handles);
    return *this;
  }

  TaskHandle start(TaskRunner &runner, Task task);

  void cancelAll() {
    for (const TaskHandle &handle : this->handles)
      handle.cancel();
    this->handles.clear();
  }
};

class TaskRunner {
  friend class TaskHandle;

private:
  struct Entry {
    std::uint64_t id = 0;
    Task task;
    bool cancelled = false;
  };

  std::deque<Entry> tasks;
  std::uint64_t nextId = 1;
  Entry *current = nullptr;

  bool isDone(std::uint64_t id) const;
  void cancel(std::uint64_t id);
  void updatePhase(TaskPhase phase, float dt);

public:
  TaskHandle start(Task task);
  void updateFixed(float dt);
  void updateFrame(float dt);
  void clear();
};

inline TaskHandle TaskScope::start(TaskRunner &runner, Task task) {
  TaskHandle handle = runner.start(std::move(task));
  if (handle.isValid())
    this->handles.push_back(handle);
  return handle;
}

inline bool TaskHandle::isDone() const {
  if (this->runner == nullptr || this->id == 0)
    return true;

  return this->runner->isDone(this->id);
}

inline void TaskHandle::cancel() const {
  if (this->runner == nullptr || this->id == 0)
    return;

  this->runner->cancel(this->id);
}

} // namespace celeste::script
