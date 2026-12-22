#include "game/entity/obstacle/crumble_block.h"

#include "game/asset/level_asset.h"
#include "game/audio/sfx.h"
#include "game/entity/player.h"
#include "game/map/room.h"

namespace celeste::game {

using namespace celeste::math;

namespace {

constexpr float SHAKE_SECONDS = 0.6f;
constexpr float RESPAWN_SECONDS = 2.0f;

} // namespace

CrumbleBlock::CrumbleBlock(const Vec2 &position, float width,
                           const std::string &tileType)
    : SolidBlock(position, width, 8.0f, tileType) {}

void CrumbleBlock::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  CrumbleBlock &block = room.spawn<CrumbleBlock>(
      position, data.width, data.getString("tiletype", "3"));
  block.setOrder(room.getRenderOrder() + 9000);
}

void CrumbleBlock::checkTrigger(Player &player) {
  if (player.isDead())
    return;

  if (this->state == State::Idle && this->solid &&
      this->hasPlayerRider(player)) {
    this->state = State::Shaking;
    this->shakeTimer = SHAKE_SECONDS;
    return;
  }

  if (this->state == State::Shaking && this->shakeTimer <= 0.0f &&
      !this->hasPlayerRider(player))
    this->fall();

  if (this->state == State::Fallen && this->respawnTimer <= 0.0f &&
      !this->overlapsPlayer(player)) {
    this->state = State::Idle;
    this->setSolid(true);
  }
}

void CrumbleBlock::update(float dt) {
  SolidBlock::update(dt);

  if (this->state == State::Shaking && this->shakeTimer > 0.0f)
    this->shakeTimer -= dt;
  else if (this->state == State::Fallen && this->respawnTimer > 0.0f)
    this->respawnTimer -= dt;
}

void CrumbleBlock::fall() {
  this->state = State::Fallen;
  this->respawnTimer = RESPAWN_SECONDS;
  this->setSolid(false);

  if (this->getScene() != nullptr)
    playSfx(*this->getScene(),
            "audio/sfx/general/platform_disintegrate.ogg");
}

} // namespace celeste::game
