#pragma once

namespace celeste::game {

class Player;
class Room;

// 数值越小越先执行；同阶段内保持生成顺序。
enum class RoomEntityPhase {
  Vehicle = 0,
  Obstacle = 1,
  Decorator = 2,
  Npc = 3,
  Bird = 4,
  Checkpoint = 5,
  Bridge = 6,
  Count,
};

// 需要参与房间固定更新、表现更新、激活/停用的实体实现此接口。
class RoomEntity {
public:
  virtual ~RoomEntity() = default;

  virtual RoomEntityPhase getRoomPhase() const = 0;

  virtual void onRoomUpdate(float dt, Player &player) {}
  virtual void onRoomPresent(float alpha) {}
  virtual void onRoomVisualUpdate(float dt) {}
  virtual void onRoomActivate(Room &room) {}
  virtual void onRoomDeactivate() {}
};

} // namespace celeste::game
