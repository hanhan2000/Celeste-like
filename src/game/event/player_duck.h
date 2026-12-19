#pragma once

#include "engine/event/event.h"

enum class PlayerDuckType {
  Duck,
  Stand,
};

class PlayerDuckEvent : public Event {
private:
  PlayerDuckType type;

public:
  explicit PlayerDuckEvent(PlayerDuckType type) : type(type) {}

  PlayerDuckType getType() const { return this->type; }
};
