#pragma once

#include "engine/event/event.h"

#include <string>
#include <utility>

namespace celeste::game {

class StrawberryCollectedEvent final : public event::Event {
private:
  std::string levelName;
  int entityId = -1;
  bool golden = false;
  bool winged = false;

public:
  StrawberryCollectedEvent(std::string levelName, int entityId, bool golden,
                           bool winged)
      : levelName(std::move(levelName)), entityId(entityId), golden(golden),
        winged(winged) {}

  const std::string &getLevelName() const { return this->levelName; }
  int getEntityId() const { return this->entityId; }
  bool isGolden() const { return this->golden; }
  bool isWinged() const { return this->winged; }
};

} // namespace celeste::game
