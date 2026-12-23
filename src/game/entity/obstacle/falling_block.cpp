#include "game/entity/obstacle/falling_block.h"

#include "engine/physics/body2d.h"
#include "game/asset/level_asset.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;

namespace {

constexpr const char *FALL_SHAKE_SOUND =
    "audio/sfx/general/fallblock_shake.ogg";
constexpr const char *FALL_IMPACT_SOUND =
    "audio/sfx/general/fallblock_impact.ogg";

constexpr float SHAKE_SECONDS = 0.2f;
constexpr float WAIT_SECONDS = 0.4f;
constexpr float FALL_ACCELERATION = 500.0f;
constexpr float FALL_MAX_SPEED = 160.0f;

} // namespace

FallingBlock::FallingBlock(Room &room, const Vec2 &position, float width,
                           float height, const std::string &tileType,
                           bool climbFall)
    : SolidBlock(position, width, height, tileType), room(&room),
      climbFall(climbFall) {}

void FallingBlock::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  FallingBlock &block = room.spawn<FallingBlock>(
      room, position, data.width, data.height,
      data.getString("tiletype", "3"), data.getBool("climbFall", true));
  block.setOrder(room.getRenderOrder() + 9000);
}

bool FallingBlock::touchesPlayer(const Player &rider) const {
  if (this->hasPlayerRider(rider))
    return true;
  if (!this->climbFall)
    return false;

  const AABB2D block = this->body->getBounds();
  const AABB2D bounds = rider.getBody()->getBounds();
  const bool vertical =
      bounds.max.getY() > block.min.getY() + 1.0f &&
      bounds.min.getY() < block.max.getY() - 1.0f;
  const bool leftSide = std::fabs(bounds.max.getX() - block.min.getX()) <= 1.0f;
  const bool rightSide = std::fabs(bounds.min.getX() - block.max.getX()) <= 1.0f;
  return vertical && (leftSide || rightSide);
}

void FallingBlock::checkTrigger(Player &player) {
  this->player = &player;
}

bool FallingBlock::hasSolidBelow(float distance) const {
  if (this->room == nullptr)
    return true;

  const AABB2D bounds = this->body->getBounds();
  const float nextBottom = bounds.max.getY() + distance;

  for (float x = bounds.min.getX() + 2.0f; x < bounds.max.getX(); x += 8.0f) {
    if (this->room->isSolidAt(static_cast<int>(std::floor(x)),
                               static_cast<int>(std::floor(nextBottom))))
      return true;
  }

  return false;
}

void FallingBlock::startFalling() {
  this->state = State::Falling;
  this->fallSpeed = 0.0f;
}

void FallingBlock::update(float dt) {
  switch (this->state) {
  case State::Idle:
    if (this->player == nullptr || this->player->isDead() ||
        !this->touchesPlayer(*this->player))
      break;
    this->state = State::Shaking;
    this->timer = SHAKE_SECONDS;
    if (this->getScene() != nullptr)
      playSfx(*this->getScene(), FALL_SHAKE_SOUND);
    break;
  case State::Shaking:
    this->timer -= dt;
    if (this->timer > 0.0f)
      break;
    this->state = State::Waiting;
    this->timer = WAIT_SECONDS;
    break;
  case State::Waiting:
    this->timer -= dt;
    if (this->player != nullptr && !this->player->isDead() &&
        this->touchesPlayer(*this->player) && this->timer > 0.0f)
      break;
    this->startFalling();
    break;
  case State::Falling: {
    this->fallSpeed =
        std::min(FALL_MAX_SPEED, this->fallSpeed + FALL_ACCELERATION * dt);
    const float distance = this->fallSpeed * dt;
    if (this->hasSolidBelow(distance)) {
      this->state = State::Landed;
      if (this->getScene() != nullptr)
        playSfx(*this->getScene(), FALL_IMPACT_SOUND);
      break;
    }

    const Vec2 delta{0.0f, distance};
    if (this->player != nullptr && !this->player->isDead() &&
        this->hasPlayerRider(*this->player)) {
      Body2D *body = this->player->getBody();
      body->setPosition(body->getPosition() + delta);
    }

    this->body->setPosition(this->body->getPosition() + delta);
    this->renderPosition = this->body->getPosition();

    const LevelAsset &asset = this->room->getAsset();
    const float mapBottom =
        static_cast<float>(asset.getY() + asset.getHeight());
    if (this->body->getBounds().min.getY() > mapBottom + 16.0f) {
      this->room->despawn(*this);
      return;
    }
    break;
  }
  case State::Landed:
    break;
  }
}

} // namespace celeste::game
