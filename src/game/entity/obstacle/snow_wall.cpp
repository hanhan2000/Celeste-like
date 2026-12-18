#include "game/entity/obstacle/snow_wall.h"

#include "engine/asset/asset.h"
#include "engine/particle/particle_manager.h"
#include "engine/scenes/scene.h"
#include "game/entity/player.h"
#include "game/particle/particle_presets.h"
#include "game/particle/sprite_particle.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <numbers>

SnowWall::SnowWall(const Vec2 &start, const Vec2 &end, float width,
                   float height)
    : start(start), end(end) {
  this->body->getCollider().setSize({width, height});
  this->body->setMode(BodyMode::KINEMATIC);
  this->body->setCollidesTerrian(false);
  this->body->setSolid(true);
  this->body->setPosition(this->start);
  this->renderPosition = this->start;

  // 触发区域：雪墙横向占位，纵向从墙底到落点底部的地面
  this->triggerLeft = this->start.getX();
  this->triggerRight = this->end.getX() + width;
  this->triggerTop = this->start.getY() + height;
  this->triggerBottom = this->end.getY() + height;
}

void SnowWall::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  this->particles = scene->getService<ParticleManager>();
  this->presets = scene->getService<ParticlePresets>();

  AssetManager *assets = scene->getService<AssetManager>();
  if (assets == nullptr)
    return;

  Autotiler autotiler;
  if (!autotiler.load(*assets, "tilesets/tilesets.json", "foreground")) {
    std::fprintf(stderr, "SnowWall tileset 加载失败\n");
    return;
  }

  const Vec2 &size = this->body->getCollider().getSize();
  this->tiles = autotiler.generateBox('3', static_cast<int>(size.getX() / 8.0f),
                                      static_cast<int>(size.getY() / 8.0f));
}

bool SnowWall::playerInTrigger(const Body2D &body) const {
  const Collider2D &collider = body.getCollider();
  const Vec2 position = body.getPosition() + collider.getOffset();
  const Vec2 &size = collider.getSize();

  return position.getX() < this->triggerRight &&
         position.getX() + size.getX() > this->triggerLeft &&
         position.getY() < this->triggerBottom &&
         position.getY() + size.getY() > this->triggerTop;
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

  this->trigger();
}

void SnowWall::trigger() {
  if (this->state != State::Idle)
    return;

  this->state = State::Shaking;
  this->shakeTimer = SnowWall::SHAKE_DURATION;
  this->shakeOffset = Vec2{};
  this->body->getVelocity() = Vec2{};

  // TODO: 原版抖动音效与手柄震动
}

void SnowWall::startFalling() {
  if (this->state != State::Shaking)
    return;

  this->state = State::Falling;
  this->fallTime = 0.0f;
  this->lastFallPosition = this->body->getPosition();
  this->shakeOffset = Vec2{};
  this->body->getVelocity() = Vec2{};

  this->emitFallParticles();

  // TODO: 原版抖动结束音效
}

void SnowWall::emitFallParticles() {
  if (this->particles == nullptr || this->presets == nullptr)
    return;

  const Vec2 position = this->body->getPosition();
  const Vec2 &size = this->body->getCollider().getSize();
  const float direction = std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> offset(-4.0f, 4.0f);

  for (float x = 2.0f; x < size.getX(); x += 4.0f) {
    const Vec2 base{position.getX() + x, position.getY()};

    for (int i = 0; i < 2; i++) {
      const Vec2 dustPosition{base.getX() + offset(this->random),
                              base.getY() + offset(this->random)};
      this->particles->add(static_cast<int>(GameDepth::FrontParticles),
                           SpriteParticle::create(this->presets->getDust(),
                                                  dustPosition, direction,
                                                  this->random));

      const Vec2 fallPosition{base.getX() + offset(this->random),
                              base.getY() + offset(this->random)};
      this->particles->add(static_cast<int>(GameDepth::FrontParticles),
                           SpriteParticle::create(this->presets->getFallDustB(),
                                                  fallPosition, direction,
                                                  this->random));
    }
  }
}

void SnowWall::emitLandParticles() {
  if (this->particles == nullptr || this->presets == nullptr)
    return;

  const Vec2 position = this->body->getPosition();
  const Vec2 &size = this->body->getCollider().getSize();
  const float bottom = position.getY() + size.getY();
  const float direction = -std::numbers::pi_v<float> * 0.5f;
  std::uniform_real_distribution<float> offset(-4.0f, 4.0f);

  for (float x = 0.0f; x <= size.getX(); x += 4.0f) {
    const Vec2 base{position.getX() + x, bottom};

    const Vec2 dustPosition{base.getX() + offset(this->random),
                            base.getY() + offset(this->random)};
    this->particles->add(static_cast<int>(GameDepth::ForegroundParticles),
                         SpriteParticle::create(this->presets->getDust(),
                                                dustPosition, direction,
                                                this->random));

    const float landDirection =
        x < size.getX() * 0.5f ? std::numbers::pi_v<float> : 0.0f;
    const Vec2 landPosition{base.getX() + offset(this->random),
                            base.getY() + offset(this->random)};
    this->particles->add(static_cast<int>(GameDepth::ForegroundParticles),
                         SpriteParticle::create(this->presets->getLandDust(),
                                                landPosition, landDirection,
                                                this->random));
  }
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

  // 只有实际下落时才推进进度，被玩家挡住时保持当前进度
  if (movement.length() > 0.0001f) {
    this->fallTime = std::min(this->fallTime + dt, SnowWall::FALL_DURATION);
    this->lastFallPosition = position;
  }

  if (this->fallTime >= SnowWall::FALL_DURATION &&
      (position - this->end).length() <= 0.01f) {
    this->state = State::Fallen;
    this->body->getVelocity() = Vec2{};

    this->emitLandParticles();

    // TODO: 原版落地音效与镜头震动
    return;
  }

  // TODO: 原版移动固体压到玩家时会击杀玩家，当前由玩家挡住雪墙
  const float nextTime = std::min(this->fallTime + dt, SnowWall::FALL_DURATION);
  const float t = nextTime / SnowWall::FALL_DURATION;
  const Vec2 target = this->start + (this->end - this->start) * (t * t * t);

  this->body->getVelocity() = (target - position) * (1.0f / dt);
}

void SnowWall::draw(Paint &paint) {
  const Vec2 &position = this->renderPosition;
  const int depth = static_cast<int>(GameDepth::SnowWall);

  for (int row = 0; row < this->tiles.rows; row++) {
    for (int col = 0; col < this->tiles.cols; col++) {
      const Subtexture &tile =
          this->tiles.tiles[static_cast<size_t>(row) * this->tiles.cols + col];
      if (tile.isEmpty())
        continue;

      paint.draw(tile,
                 position.getX() + this->shakeOffset.getX() +
                     static_cast<float>(col) * 8.0f,
                 position.getY() + this->shakeOffset.getY() +
                     static_cast<float>(row) * 8.0f,
                 1.0f, 1.0f, 1.0f, 1.0f, depth);
    }
  }
}

void SnowWall::present(float alpha) {
  const Vec2 &previous = this->body->getPreviousPosition();
  const Vec2 &position = this->body->getPosition();

  this->renderPosition = previous + (position - previous) * alpha;
}
