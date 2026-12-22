#pragma once

#include "game/entity/obstacle/solid_block.h"

namespace celeste::game {

class Room;
struct EntityData;

class CrumbleBlock : public SolidBlock {
private:
  enum class State { Idle, Shaking, Fallen };

  State state = State::Idle;
  float shakeTimer = 0.0f;
  float respawnTimer = 0.0f;

  void fall();

public:
  CrumbleBlock(const math::Vec2 &position, float width,
               const std::string &tileType);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void update(float dt) override;
};

} // namespace celeste::game
