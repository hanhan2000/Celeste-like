#pragma once

#include "engine/event/event.h"

#include <string>
#include <utility>

namespace celeste::game {

class MapEventTriggeredEvent final : public event::Event {
private:
  std::string name;

public:
  explicit MapEventTriggeredEvent(std::string name)
      : name(std::move(name)) {}

  const std::string &getName() const { return this->name; }
};

} // namespace celeste::game
