#pragma once

#include "engine/input/input_context.h"
#include "engine/service/service.h"

#include <vector>

class Window;

class InputRouter : public Service {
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

  Window *window = nullptr;
  std::vector<Entry> contexts;
  int lockCount = 0;

  void releaseAllContexts();

public:
  InputRouter() = default;
  ~InputRouter() override = default;

  InputRouter(const InputRouter &) = delete;
  InputRouter &operator=(const InputRouter &) = delete;

  bool initialize(ServiceHost &host) override;

  void pushContext(InputContext &context, bool blocksLower = true);
  void removeContext(InputContext &context);

  Lock lock();

  void update();
};
