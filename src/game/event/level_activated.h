#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class Level;

class LevelActivatedEvent final : public event::Event {
private:
  Level &level;

public:
  explicit LevelActivatedEvent(Level &level) : level(level) {}

  Level &getLevel() const { return this->level; }
};

} // namespace celeste::game
