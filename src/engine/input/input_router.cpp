#include "engine/input/input_router.h"

#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <algorithm>

namespace celeste::input {

using namespace celeste::service;
using namespace celeste::window;

InputRouter::Lock::Lock(InputRouter &router) : router(&router) {
  this->router->lockCount++;
  if (this->router->lockCount == 1) {
    if (this->router->window != nullptr)
      this->router->suppressHeldKeys();
    this->router->releaseAllContexts();
  }
}

InputRouter::Lock::Lock(Lock &&other) noexcept : router(other.router) {
  other.router = nullptr;
}

InputRouter::Lock &InputRouter::Lock::operator=(Lock &&other) noexcept {
  if (this != &other) {
    this->release();
    this->router = other.router;
    other.router = nullptr;
  }
  return *this;
}

InputRouter::Lock::~Lock() { this->release(); }

void InputRouter::Lock::release() {
  if (this->router == nullptr)
    return;

  this->router->lockCount--;
  this->router = nullptr;
}

InputRouter::Barrier::Barrier(InputRouter &router) : router(&router) {
  this->barrierId = this->router->nextBarrierId++;
  this->router->contexts.push_back(Entry{nullptr, true, this->barrierId});
  this->router->releaseAllContexts();
  if (this->router->window != nullptr)
    this->router->suppressHeldKeys();
}

InputRouter::Barrier::Barrier(Barrier &&other) noexcept
    : router(other.router), barrierId(other.barrierId) {
  other.router = nullptr;
  other.barrierId = 0;
}

InputRouter::Barrier &
InputRouter::Barrier::operator=(Barrier &&other) noexcept {
  if (this == &other)
    return *this;

  this->release();
  this->router = other.router;
  this->barrierId = other.barrierId;
  other.router = nullptr;
  other.barrierId = 0;
  return *this;
}

InputRouter::Barrier::~Barrier() { this->release(); }

void InputRouter::Barrier::release() {
  if (this->router == nullptr)
    return;

  auto &entries = this->router->contexts;
  entries.erase(std::remove_if(entries.begin(), entries.end(),
                               [this](const Entry &entry) {
                                 return entry.barrierId == this->barrierId;
                               }),
                entries.end());

  if (this->router->window != nullptr)
    this->router->suppressHeldKeys();

  this->router = nullptr;
  this->barrierId = 0;
}

bool InputRouter::initialize(ServiceHost &host) {
  this->window = host.require<Window>();
  return this->window != nullptr;
}

void InputRouter::pushContext(InputContext &context, bool blocksLower) {
  this->contexts.push_back(Entry{&context, blocksLower, 0});
}

void InputRouter::removeContext(InputContext &context) {
  const auto it =
      std::find_if(this->contexts.begin(), this->contexts.end(),
                   [&context](const Entry &entry) {
                     return entry.context == &context;
                   });
  if (it == this->contexts.end())
    return;

  context.releaseAll();
  this->contexts.erase(it);
}

InputRouter::Lock InputRouter::lock() { return Lock(*this); }

InputRouter::Barrier InputRouter::barrier() { return Barrier(*this); }

void InputRouter::releaseAllContexts() {
  for (Entry &entry : this->contexts) {
    if (entry.context == nullptr)
      continue;
    entry.context->releaseAll();
  }
}

void InputRouter::suppressHeldKeys() {
  for (int i = 0; i < static_cast<int>(KeyCode::KEY_COUNT); i++) {
    const auto key = static_cast<KeyCode>(i);
    if (this->window->isKeyPressed(key))
      this->suppressedKeys.insert(key);
  }
}

void InputRouter::update() {
  if (this->window == nullptr)
    return;

  if (this->lockCount > 0) {
    this->suppressHeldKeys();
    return;
  }

  for (auto it = this->suppressedKeys.begin();
       it != this->suppressedKeys.end();) {
    if (!this->window->isKeyPressed(*it))
      it = this->suppressedKeys.erase(it);
    else
      ++it;
  }

  const std::vector<Entry> snapshot = this->contexts;

  for (auto it = snapshot.rbegin(); it != snapshot.rend(); ++it) {
    if (this->lockCount > 0)
      return;

    const auto live = std::find_if(
        this->contexts.begin(), this->contexts.end(),
        [&it](const Entry &entry) {
          if (it->context == nullptr)
            return entry.barrierId == it->barrierId;
          return entry.context == it->context;
        });
    if (live == this->contexts.end())
      continue;

    if (it->context == nullptr) {
      if (it->blocksLower)
        return;
      continue;
    }

    InputContext &context = *it->context;
    std::vector<std::function<void()>> callbacks;
    context.getMapping().update(
        [this](KeyCode key) {
          return this->window->isKeyPressed(key) &&
                 !this->suppressedKeys.contains(key);
        },
        callbacks);

    for (const std::function<void()> &callback : callbacks) {
      if (this->lockCount > 0)
        return;
      const bool stillActive =
          std::any_of(this->contexts.begin(), this->contexts.end(),
                      [&context](const Entry &entry) {
                        return entry.context == &context;
                      });
      if (!stillActive)
        return;
      callback();
    }

    if (it->blocksLower)
      break;
  }
}

} // namespace celeste::input
