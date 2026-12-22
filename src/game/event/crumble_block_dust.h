#pragma once

#include "engine/event/event.h"
#include "engine/math/vec.h"

#include <utility>
#include <vector>

namespace celeste::game {

class CrumbleBlockDustEvent : public event::Event {
private:
  std::vector<math::Vec2> positions;

public:
  explicit CrumbleBlockDustEvent(std::vector<math::Vec2> positions)
      : positions(std::move(positions)) {}

  const std::vector<math::Vec2> &getPositions() const {
    return this->positions;
  }
};

} // namespace celeste::game
