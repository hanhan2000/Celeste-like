#pragma once

#include "engine/event/event.h"

namespace celeste::game {

class Room;

class RoomActivatedEvent final : public event::Event {
private:
  Room &room;

public:
  explicit RoomActivatedEvent(Room &room) : room(room) {}

  Room &getRoom() const { return this->room; }
};

} // namespace celeste::game
