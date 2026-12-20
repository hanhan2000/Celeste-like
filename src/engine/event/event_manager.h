#pragma once

#include "engine/event/event.h"
#include "engine/service/service.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

namespace celeste::event {

class EventManager : public service::Service {
private:
  struct Handler {
    std::uint64_t id = 0;
    std::function<void(const Event &)> callback;
  };

  struct Registry {
    std::unordered_map<std::type_index, std::vector<Handler>> handlers;
    std::uint64_t nextId = 1;
  };

  std::shared_ptr<Registry> registry = std::make_shared<Registry>();

  static void unsubscribe(const std::shared_ptr<Registry> &registry,
                          std::type_index type, std::uint64_t id) {
    const auto it = registry->handlers.find(type);
    if (it == registry->handlers.end())
      return;

    auto &handlers = it->second;
    handlers.erase(std::remove_if(handlers.begin(), handlers.end(),
                                  [id](const Handler &handler) {
                                    return handler.id == id;
                                  }),
                   handlers.end());
    if (handlers.empty())
      registry->handlers.erase(it);
  }

public:
  class Subscription {
  private:
    friend class EventManager;

    std::weak_ptr<Registry> registry;
    std::type_index type{typeid(void)};
    std::uint64_t id = 0;

    Subscription(const std::shared_ptr<Registry> &registry,
                 std::type_index type, std::uint64_t id)
        : registry(registry), type(type), id(id) {}

    void release() {
      const std::shared_ptr<Registry> shared = this->registry.lock();
      if (shared == nullptr || this->id == 0)
        return;

      EventManager::unsubscribe(shared, this->type, this->id);
      this->id = 0;
    }

  public:
    Subscription() = default;

    ~Subscription() { this->release(); }

    Subscription(const Subscription &) = delete;
    Subscription &operator=(const Subscription &) = delete;

    Subscription(Subscription &&other) noexcept
        : registry(std::move(other.registry)), type(other.type),
          id(other.id) {
      other.id = 0;
    }

    Subscription &operator=(Subscription &&other) noexcept {
      if (this == &other)
        return *this;

      this->release();
      this->registry = std::move(other.registry);
      this->type = other.type;
      this->id = other.id;
      other.id = 0;
      return *this;
    }
  };

  template <typename EventType, typename Callback>
  Subscription subscribe(Callback &&callback) {
    static_assert(std::is_base_of_v<Event, EventType>);

    const std::type_index type(typeid(EventType));
    const std::uint64_t id = this->registry->nextId++;
    auto &list = this->registry->handlers[type];

    list.push_back({id, [callback = std::forward<Callback>(callback)](
                            const Event &event) {
                     callback(static_cast<const EventType &>(event));
                   }});
    return Subscription(this->registry, type, id);
  }

  template <typename EventType>
  void emit(const EventType &event) const {
    static_assert(std::is_base_of_v<Event, EventType>);

    const std::shared_ptr<Registry> registry = this->registry;
    const std::type_index type(typeid(EventType));
    const auto it = registry->handlers.find(type);
    if (it == registry->handlers.end())
      return;

    const auto list = it->second;
    for (const Handler &handler : list) {
      const auto live = registry->handlers.find(type);
      if (live == registry->handlers.end())
        return;

      const auto &handlers = live->second;
      const bool active =
          std::any_of(handlers.begin(), handlers.end(),
                      [&handler](const Handler &entry) {
                        return entry.id == handler.id;
                      });
      if (active)
        handler.callback(event);
    }
  }
};

} // namespace celeste::event
