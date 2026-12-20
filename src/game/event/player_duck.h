#pragma once

#include "engine/event/event.h"

namespace celeste::game {

enum class PlayerDuckType {
  Duck,
  Stand,
};

class PlayerDuckEvent : public event::Event {
private:
  PlayerDuckType type;

public:
  explicit PlayerDuckEvent(PlayerDuckType type) : type(type) {}

  PlayerDuckType getType() const { return this->type; }
};

} // namespace celeste::game
