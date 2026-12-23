#pragma once

#include "engine/entity/entity2d.h"
#include "game/map/room_entity.h"

namespace celeste::game {

class Player;

class Decorator : public entity::Entity2D, public RoomEntity {
public:
  RoomEntityPhase getRoomPhase() const override {
    return RoomEntityPhase::Decorator;
  }

  void onRoomUpdate(float dt, Player &) override { this->update(dt); }

  void onRoomPresent(float alpha) override { this->present(alpha); }

  virtual void present(float alpha) {}
};

} // namespace celeste::game
