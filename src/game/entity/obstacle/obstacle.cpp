#include "game/entity/obstacle/obstacle.h"

#include "engine/physics/body2d.h"
#include "engine/scene/scene.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

namespace celeste::game {

void Obstacle::onRoomUpdate(float dt, Player &player) {
  if (!player.isDead())
    this->checkTrigger(player);

  this->update(dt);
}

void Obstacle::onRoomPresent(float alpha) { this->present(alpha); }

void Obstacle::onRoomActivate(Room &room) {
  this->getBody()->attach(room.getScene().getPhysicsSpace().getWorld2D());
}

void Obstacle::onRoomDeactivate() { this->getBody()->detach(); }

} // namespace celeste::game
