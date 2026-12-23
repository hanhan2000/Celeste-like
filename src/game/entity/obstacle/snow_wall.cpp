#include "game/entity/obstacle/snow_wall.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/entity/player/player.h"
#include "game/event/snow_wall_fall.h"
#include "game/event/snow_wall_land.h"
#include "game/event/snow_wall_shake.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"
#include "game/map/room.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::event;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

SnowWall::SnowWall(const Vec2 &start, const Vec2 &end, float width,
                   float height)
    : start(start), end(end) {
  this->body->addBoxColliderFromTopLeft({width, height});
  this->body->setMode(BodyMode::Kinematic);
  this->body->setPusher(true);
  this->body->getFilter() =
      CollisionFilter{LayerObstacle, LayerWorld | LayerPlayer};
  this->body->setPosition(this->start);
  this->renderPosition = this->start;

  // 触发区域：雪墙横向占位，纵向从墙底到落点底部的地面
  this->triggerLeft = this->start.getX();
  this->triggerRight = this->end.getX() + width;
  this->triggerTop = this->start.getY() + height;
  this->triggerBottom = this->end.getY() + height;
}

void SnowWall::spawn(Room &room, const EntityData &data) {
  if (data.nodes.empty())
    return;
  if (data.width <= 0.0f || data.height <= 0.0f)
    return;

  const Vec2 offset{static_cast<float>(room.getAsset().getX()),
                    static_cast<float>(room.getAsset().getY())};
  const Vec2 start = offset + Vec2{data.x, data.y};
  const Vec2 end = offset + Vec2{data.nodes[0].x, data.nodes[0].y};

  SnowWall &wall =
      room.spawn<SnowWall>(start, end, data.width, data.height);
  wall.setOrder(room.getRenderOrder() + 1000);
}

void SnowWall::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Autotiler autotiler;
  if (!autotiler.load(scene->getAssets(), "tilesets/tilesets.json",
                      "foreground")) {
    std::fprintf(stderr, "SnowWall tileset 加载失败\n");
    return;
  }

  const Vec2 size = this->body->getBoundsSize();
  this->tiles = autotiler.generateBox('3', static_cast<int>(size.getX() / 8.0f),
                                      static_cast<int>(size.getY() / 8.0f));
}

const Body2D *SnowWall::getSolidBody() const { return this->body.get(); }

Vec2 SnowWall::getShakeOffset() const { return this->shakeOffset; }

bool SnowWall::playerInTrigger(const Body2D &body) const {
  const AABB2D bounds = body.getBounds();

  return bounds.min.getX() < this->triggerRight &&
         bounds.max.getX() > this->triggerLeft &&
         bounds.min.getY() < this->triggerBottom &&
         bounds.max.getY() > this->triggerTop;
}

void SnowWall::checkTrigger(Player &player) {
  if (this->state == State::Shaking) {
    if (!this->playerInTrigger(*player.getBody()))
      this->startFalling();
    return;
  }

  if (this->state != State::Idle)
    return;

  if (!this->playerInTrigger(*player.getBody()))
    return;

  this->startShaking();
}

void SnowWall::startShaking() {
  if (this->state != State::Idle)
    return;

  this->state = State::Shaking;
  this->shakeTimer = SnowWall::SHAKE_DURATION;
  this->shakeOffset = Vec2{};
  this->body->getVelocity() = Vec2{};

  // TODO: 原版手柄震动

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  EventManager *events = scene->getService<EventManager>();
  if (events == nullptr)
    return;

  events->emit(SnowWallShakeEvent(*this, this->body->getPosition(),
                                  this->body->getBoundsSize()));
}

void SnowWall::startFalling() {
  if (this->state != State::Shaking)
    return;

  this->state = State::Falling;
  this->fallTime = 0.0f;
  this->lastFallPosition = this->body->getPosition();
  this->shakeOffset = Vec2{};
  this->body->getVelocity() = Vec2{};

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  EventManager *events = scene->getService<EventManager>();
  if (events == nullptr)
    return;

  events->emit(SnowWallFallEvent(*this, this->body->getPosition(),
                                 this->body->getBoundsSize()));
}

void SnowWall::update(float dt) {
  if (this->state == State::Shaking) {
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    auto pick = [this, &chance]() {
      if (chance(this->random) < 0.5f)
        return 0.0f;
      return chance(this->random) < 0.5f ? -1.0f : 1.0f;
    };
    this->shakeOffset = {pick(), pick()};

    this->shakeTimer -= dt;
    if (this->shakeTimer > 0.0f)
      return;

    this->startFalling();
  }

  if (this->state != State::Falling) {
    this->body->getVelocity() = Vec2{};
    return;
  }

  const Vec2 &position = this->body->getPosition();
  const Vec2 movement = position - this->lastFallPosition;

  // 只有实际下落时才推进进度，被挡停时保持当前进度
  if (movement.length() > 0.0001f) {
    this->fallTime = std::min(this->fallTime + dt, SnowWall::FALL_DURATION);
    this->lastFallPosition = position;
  }

  if (this->fallTime >= SnowWall::FALL_DURATION &&
      (position - this->end).length() <= 0.01f) {
    this->state = State::Fallen;
    this->body->getVelocity() = Vec2{};

    Scene *scene = this->getScene();
    if (scene == nullptr)
      return;

    EventManager *events = scene->getService<EventManager>();
    if (events == nullptr)
      return;

    events->emit(SnowWallLandEvent(this->body->getPosition(),
                                   this->body->getBoundsSize()));

    // TODO: 原版镜头震动
    return;
  }

  const float nextTime = std::min(this->fallTime + dt, SnowWall::FALL_DURATION);
  const float t = nextTime / SnowWall::FALL_DURATION;
  const Vec2 target = this->start + (this->end - this->start) * (t * t * t);

  this->body->getVelocity() = (target - position) * (1.0f / dt);
}

void SnowWall::draw(Canvas2D &canvas) {
  const Vec2 &position = this->renderPosition;
  const int depth = static_cast<int>(GameDepth::SnowWall);

  for (int row = 0; row < this->tiles.rows; row++) {
    for (int col = 0; col < this->tiles.cols; col++) {
      const Subtexture &tile =
          this->tiles.tiles[static_cast<size_t>(row) * this->tiles.cols + col];
      if (tile.isEmpty())
        continue;

      canvas.draw(tile,
                  position.getX() + this->shakeOffset.getX() +
                      static_cast<float>(col) * 8.0f,
                  position.getY() + this->shakeOffset.getY() +
                      static_cast<float>(row) * 8.0f,
                  Color::WHITE, depth);
    }
  }
}

void SnowWall::present(float alpha) {
  this->renderPosition = this->body->getRenderPosition(alpha);
}

} // namespace celeste::game
