#pragma once

#include "game/asset/level_asset.h"

#include <memory>
#include <string>

namespace celeste::game {

class Room;
class Player;

class Trigger {
private:
  bool playerInside = false;

protected:
  Room &room;
  const TriggerData &data;

  math::Vec2 position;
  float width = 0.0f;
  float height = 0.0f;

  bool overlaps(const Player &player) const;
  float getPositionLerp(const Player &player, const std::string &mode) const;

  virtual void onEnter(Player &) {}
  virtual void onStay(Player &) {}
  virtual void onLeave(Player &) {}

public:
  Trigger(Room &room, const TriggerData &data);
  virtual ~Trigger() = default;

  void update(Player &player);

  bool hasPlayerInside() const { return this->playerInside; }
};

std::unique_ptr<Trigger> createTrigger(Room &room, const TriggerData &data);

} // namespace celeste::game
