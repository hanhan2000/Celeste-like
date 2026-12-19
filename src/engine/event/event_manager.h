#pragma once

#include "engine/event/event.h"
#include "engine/service/service.h"

#include <functional>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>

class EventManager : public Service {
private:
  using Handler = std::function<void(const Event &)>;

  std::unordered_map<std::type_index, std::vector<Handler>> handlers;

public:
  template <typename EventType, typename Callback>
  void subscribe(Callback &&callback) {
    static_assert(std::is_base_of_v<Event, EventType>);

    auto &list = this->handlers[std::type_index(typeid(EventType))];

    list.emplace_back(
        [callback = std::forward<Callback>(callback)](const Event &event) {
          callback(static_cast<const EventType &>(event));
        });
  }

  template <typename EventType>
  void emit(const EventType &event) const {
    static_assert(std::is_base_of_v<Event, EventType>);

    const auto it = this->handlers.find(std::type_index(typeid(EventType)));
    if (it == this->handlers.end())
      return;

    const auto list = it->second;
    for (const auto &handler : list)
      handler(event);
  }
};
