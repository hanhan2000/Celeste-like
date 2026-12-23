#pragma once

#include "engine/entity/physics_entity.h"
#include "game/map/room_entity.h"

namespace celeste::game {

class Player;
class Room;

class Obstacle : public entity::PhysicsEntity2D, public RoomEntity {
public:
  RoomEntityPhase getRoomPhase() const override {
    return RoomEntityPhase::Obstacle;
  }

  void onRoomUpdate(float dt, Player &player) override;

  void onRoomPresent(float alpha) override;

  void onRoomActivate(Room &room) override;

  void onRoomDeactivate() override;

  // Room 在固定帧更新前调用；无需接触行为的障碍使用默认实现。
  virtual void checkTrigger(Player &) {}

  // Room 在渲染插值前调用；只有需要推进渲染状态的障碍才覆盖。
  virtual void present(float) {}
};

} // namespace celeste::game
