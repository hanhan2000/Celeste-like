#pragma once

#include "engine/event/event.h"

#include <string>

namespace celeste::game {

class CheckpointActivatedEvent final : public event::Event {
private:
  std::string levelName;

public:
  explicit CheckpointActivatedEvent(const std::string &levelName)
      : levelName(levelName) {}

  const std::string &getLevelName() const { return this->levelName; }
};

} // namespace celeste::game
