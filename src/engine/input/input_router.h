#pragma once

#include "engine/input/input_context.h"
#include "engine/service/service.h"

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

private:
  struct Entry {
    InputContext *context = nullptr;
    bool blocksLower = true;
  };

  window::Window *window = nullptr;
  std::vector<Entry> contexts;
  std::unordered_set<KeyCode> suppressedKeys;
  int lockCount = 0;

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

  void update();
};

} // namespace celeste::input
