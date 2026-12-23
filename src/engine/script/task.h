#pragma once

#include <algorithm>
#include <coroutine>
#include <exception>
#include <functional>
#include <utility>

namespace celeste::script {

class Task;
class TaskAwaiter;

enum class TaskPhase {
  Frame,
  Fixed,
};

class Awaiter {
public:
  virtual ~Awaiter() = default;
  virtual bool tick(float dt) = 0;
  virtual TaskPhase getPhase() const { return TaskPhase::Frame; }
};

struct TaskPromise {
  Awaiter *waiter = nullptr;

  Task get_return_object();
  std::suspend_always initial_suspend() noexcept { return {}; }
  std::suspend_always final_suspend() noexcept { return {}; }
  void return_void() noexcept {}
  void unhandled_exception() { std::terminate(); }
};

class Task {
public:
  using Handle = std::coroutine_handle<TaskPromise>;
  using promise_type = TaskPromise;

  Task() = default;
  explicit Task(Handle handle) : handle(handle) {}

  Task(Task &&other) noexcept : handle(std::exchange(other.handle, Handle{})) {}

  Task &operator=(Task &&other) noexcept {
    if (this == &other)
      return *this;

    this->destroy();
    this->handle = std::exchange(other.handle, Handle{});
    return *this;
  }

  Task(const Task &) = delete;
  Task &operator=(const Task &) = delete;

  ~Task() { this->destroy(); }

  bool update(float dt) {
    if (this->handle == nullptr || this->handle.done())
      return true;

    TaskPromise &promise = this->handle.promise();
    if (promise.waiter != nullptr) {
      if (!promise.waiter->tick(dt))
        return false;
      promise.waiter = nullptr;
    }

    this->handle.resume();
    return this->handle.done();
  }

  bool isDone() const { return this->handle == nullptr || this->handle.done(); }

  TaskPhase getPhase() const {
    if (this->handle == nullptr || this->handle.done())
      return TaskPhase::Frame;

    Awaiter *waiter = this->handle.promise().waiter;
    return waiter != nullptr ? waiter->getPhase() : TaskPhase::Frame;
  }

  void cancel() { this->destroy(); }

  TaskAwaiter operator co_await() &&;

private:
  void destroy() {
    if (this->handle == nullptr)
      return;

    this->handle.destroy();
    this->handle = {};
  }

  Handle handle{};
};

inline Task TaskPromise::get_return_object() {
  return Task(Task::Handle::from_promise(*this));
}

class TaskAwaiter : public Awaiter {
private:
  Task task;

public:
  explicit TaskAwaiter(Task task) : task(std::move(task)) {}

  bool await_ready() {
    if (!this->task.isDone())
      this->task.update(0.0f);
    return this->task.isDone();
  }

  void await_suspend(std::coroutine_handle<TaskPromise> handle) noexcept {
    handle.promise().waiter = this;
  }

  void await_resume() noexcept {}

  bool tick(float dt) override { return this->task.update(dt); }

  TaskPhase getPhase() const override { return this->task.getPhase(); }
};

inline TaskAwaiter Task::operator co_await() && {
  return TaskAwaiter(std::move(*this));
}

class DelayAwaiter : public Awaiter {
private:
  float remaining;
  TaskPhase phase;

public:
  explicit DelayAwaiter(float seconds, TaskPhase phase = TaskPhase::Frame)
      : remaining(std::max(seconds, 0.0f)), phase(phase) {}

  bool await_ready() const noexcept { return this->remaining <= 0.0f; }

  void await_suspend(std::coroutine_handle<TaskPromise> handle) noexcept {
    handle.promise().waiter = this;
  }

  void await_resume() const noexcept {}

  bool tick(float dt) override {
    this->remaining -= dt;
    return this->remaining <= 0.0f;
  }

  TaskPhase getPhase() const override { return this->phase; }
};

inline DelayAwaiter wait(float seconds) { return DelayAwaiter(seconds); }

inline DelayAwaiter waitFixed(float seconds) {
  return DelayAwaiter(seconds, TaskPhase::Fixed);
}

class NextFrameAwaiter : public Awaiter {
public:
  bool await_ready() const noexcept { return false; }

  void await_suspend(std::coroutine_handle<TaskPromise> handle) noexcept {
    handle.promise().waiter = this;
  }

  void await_resume() const noexcept {}

  bool tick(float) override { return true; }
};

inline NextFrameAwaiter nextFrame() { return NextFrameAwaiter{}; }

class NextFixedAwaiter : public Awaiter {
public:
  bool await_ready() const noexcept { return false; }

  void await_suspend(std::coroutine_handle<TaskPromise> handle) noexcept {
    handle.promise().waiter = this;
  }

  void await_resume() const noexcept {}

  bool tick(float) override { return true; }

  TaskPhase getPhase() const override { return TaskPhase::Fixed; }
};

inline NextFixedAwaiter nextFixed() { return NextFixedAwaiter{}; }

class WaitUntilAwaiter : public Awaiter {
private:
  std::function<bool()> predicate;
  TaskPhase phase;

public:
  explicit WaitUntilAwaiter(std::function<bool()> predicate,
                            TaskPhase phase = TaskPhase::Frame)
      : predicate(std::move(predicate)), phase(phase) {}

  bool await_ready() const {
    return this->predicate == nullptr || this->predicate();
  }

  void await_suspend(std::coroutine_handle<TaskPromise> handle) noexcept {
    handle.promise().waiter = this;
  }

  void await_resume() const noexcept {}

  bool tick(float) override {
    return this->predicate == nullptr || this->predicate();
  }

  TaskPhase getPhase() const override { return this->phase; }
};

inline WaitUntilAwaiter waitUntil(std::function<bool()> predicate) {
  return WaitUntilAwaiter(std::move(predicate));
}

inline WaitUntilAwaiter waitUntilFixed(std::function<bool()> predicate) {
  return WaitUntilAwaiter(std::move(predicate), TaskPhase::Fixed);
}

} // namespace celeste::script
