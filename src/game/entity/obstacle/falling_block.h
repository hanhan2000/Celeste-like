#pragma once

#include "game/entity/obstacle/solid_block.h"

namespace celeste::game {

class Room;
struct EntityData;

class FallingBlock : public SolidBlock {
private:
  enum class State { Idle, Shaking, Waiting, Falling, Landed };

  State state = State::Idle;
  Player *player = nullptr;
  Room *room = nullptr;

  bool climbFall = true;
  float timer = 0.0f;
  float fallSpeed = 0.0f;

  bool touchesPlayer(const Player &rider) const;
  bool hasSolidBelow(float distance) const;
  void startFalling();

public:
  FallingBlock(Room &room, const math::Vec2 &position, float width,
               float height, const std::string &tileType, bool climbFall);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void update(float dt) override;
};

} // namespace celeste::game
