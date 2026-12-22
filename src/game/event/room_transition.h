#pragma once

#include "engine/event/event.h"
#include "game/map/map_layout.h"

namespace celeste::game {

class Room;

// 房间切换开始，direction 表示 target 相对 origin 的方位
class RoomTransitionEvent final : public event::Event {
private:
  Room &origin;
  Room &target;
  MapLayout::Side direction;

public:
  RoomTransitionEvent(Room &origin, Room &target, MapLayout::Side direction)
      : origin(origin), target(target), direction(direction) {}

  Room &getOrigin() const { return this->origin; }
  Room &getTarget() const { return this->target; }
  MapLayout::Side getDirection() const { return this->direction; }
};

} // namespace celeste::game
