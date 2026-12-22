#pragma once

#include "game/entity/obstacle/solid_block.h"

namespace celeste::game {

class Room;
struct EntityData;

class DashBlock : public SolidBlock {
private:
  bool permanent = true;
  bool broken = false;
  float respawnTimer = 0.0f;

  void breakBlock();

public:
  DashBlock(const math::Vec2 &position, float width, float height,
            const std::string &tileType, bool permanent);

  static void spawn(Room &room, const EntityData &data);

  void checkTrigger(Player &player) override;

  void update(float dt) override;
};

} // namespace celeste::game
