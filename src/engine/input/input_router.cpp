#include "engine/input/input_router.h"

#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <algorithm>

InputRouter::Lock::Lock(InputRouter &router) : router(&router) {
  this->router->lockCount++;
  if (this->router->lockCount == 1)
    this->router->releaseAllContexts();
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

bool InputRouter::initialize(ServiceHost &host) {
  this->window = host.require<Window>();
  return this->window != nullptr;
}

void InputRouter::pushContext(InputContext &context, bool blocksLower) {
  this->contexts.push_back(Entry{&context, blocksLower});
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

void InputRouter::releaseAllContexts() {
  for (Entry &entry : this->contexts)
    entry.context->releaseAll();
}

void InputRouter::update() {
  if (this->window == nullptr || this->lockCount > 0)
    return;

  const std::vector<Entry> snapshot = this->contexts;

  for (auto it = snapshot.rbegin(); it != snapshot.rend(); ++it) {
    if (this->lockCount > 0)
      return;

    const auto live = std::find_if(
        this->contexts.begin(), this->contexts.end(),
        [it](const Entry &entry) { return entry.context == it->context; });
    if (live == this->contexts.end())
      continue;

    InputContext &context = *it->context;
    for (auto &[key, actions] : context.getMapping().getBinds()) {
      const bool pressed = this->window->isKeyPressed(key);
      for (Action &action : actions) {
        if (this->lockCount > 0)
          return;
        action.update(pressed);
      }
    }

    if (it->blocksLower)
      break;
  }
}
