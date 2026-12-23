#include "game/entity/obstacle/dash_block.h"

#include "engine/physics/body2d.h"
#include "game/asset/level_asset.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;

namespace {

constexpr float RESPAWN_SECONDS = 2.5f;

} // namespace

DashBlock::DashBlock(const Vec2 &position, float width, float height,
                     const std::string &tileType, bool permanent)
    : SolidBlock(position, width, height, tileType),
      permanent(permanent) {}

void DashBlock::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  DashBlock &block = room.spawn<DashBlock>(
      position, data.width, data.height, data.getString("tiletype", "3"),
      data.getBool("permanent", true));
  block.setOrder(room.getRenderOrder() + 9000);
}

void DashBlock::checkTrigger(Player &player) {
  if (this->broken || player.isDead() || !player.isDashing())
    return;

  const Vec2 velocity = player.getController().getVelocity();
  if (velocity.length() <= 0.0f)
    return;

  AABB2D bounds = player.getBody()->getBounds();
  const Vec2 direction = velocity * (1.0f / velocity.length());
  const float reach = 2.0f;
  if (direction.getX() > 0.0f)
    bounds.max.setX(bounds.max.getX() + reach);
  else if (direction.getX() < 0.0f)
    bounds.min.setX(bounds.min.getX() - reach);
  if (direction.getY() > 0.0f)
    bounds.max.setY(bounds.max.getY() + reach);
  else if (direction.getY() < 0.0f)
    bounds.min.setY(bounds.min.getY() - reach);

  if (!bounds.overlaps(this->body->getBounds()))
    return;

  this->breakBlock();
}

void DashBlock::breakBlock() {
  if (this->broken)
    return;

  this->broken = true;
  this->setSolid(false);
  this->respawnTimer = this->permanent ? 0.0f : RESPAWN_SECONDS;

  const char *sound = "audio/sfx/general/wallbreak_stone.ogg";
  if (this->tileType == '3')
    sound = "audio/sfx/general/wallbreak_ice.ogg";
  else if (this->tileType == '1')
    sound = "audio/sfx/general/wallbreak_dirt.ogg";
  else if (this->tileType == '5' || this->tileType == '9')
    sound = "audio/sfx/general/wallbreak_wood.ogg";

  if (this->getScene() != nullptr)
    playSfx(*this->getScene(), sound);
}

void DashBlock::update(float dt) {
  SolidBlock::update(dt);

  if (!this->broken || this->permanent)
    return;

  this->respawnTimer -= dt;
  if (this->respawnTimer > 0.0f)
    return;

  this->broken = false;
  this->setSolid(true);
}

} // namespace celeste::game
