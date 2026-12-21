#pragma once

#include "engine/input/input_context.h"
#include "engine/service/service.h"

#include <cstdint>
#include <unordered_set>
#include <vector>

namespace celeste::window {
class Window;
}

namespace celeste::input {

class InputRouter : public service::Service {
public:
  class Lock {
  public:
    Lock() = default;
    Lock(Lock &&other) noexcept;
    Lock &operator=(Lock &&other) noexcept;
    ~Lock();

    Lock(const Lock &) = delete;
    Lock &operator=(const Lock &) = delete;

  private:
    friend class InputRouter;

    explicit Lock(InputRouter &router);
    void release();

    InputRouter *router = nullptr;
  };

  // 屏障：阻断它之前（更低层）的 InputContext，之后 push 的上下文仍可接收输入
  class Barrier {
  public:
    Barrier() = default;
    Barrier(Barrier &&other) noexcept;
    Barrier &operator=(Barrier &&other) noexcept;
    ~Barrier();

    Barrier(const Barrier &) = delete;
    Barrier &operator=(const Barrier &) = delete;

  private:
    friend class InputRouter;

    explicit Barrier(InputRouter &router);
    void release();

    InputRouter *router = nullptr;
    std::uint64_t barrierId = 0;
  };

private:
  struct Entry {
    InputContext *context = nullptr;
    bool blocksLower = true;
    std::uint64_t barrierId = 0;
  };

  window::Window *window = nullptr;
  std::vector<Entry> contexts;
  std::unordered_set<KeyCode> suppressedKeys;
  int lockCount = 0;
  std::uint64_t nextBarrierId = 1;

  void releaseAllContexts();
  void suppressHeldKeys();

public:
  InputRouter() = default;
  ~InputRouter() override = default;

  InputRouter(const InputRouter &) = delete;
  InputRouter &operator=(const InputRouter &) = delete;

  bool initialize(service::ServiceHost &host) override;

  void pushContext(InputContext &context, bool blocksLower = true);
  void removeContext(InputContext &context);

  Lock lock();
  Barrier barrier();

  void update();
};

} // namespace celeste::input
