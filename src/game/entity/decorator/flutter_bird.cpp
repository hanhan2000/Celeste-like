#include "game/entity/decorator/flutter_bird.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/easing.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/animation.h"
#include "game/asset/level_asset.h"
#include "game/entity/player.h"
#include "game/map/level.h"
#include "game/render/depth.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace celeste::game {

using namespace celeste::animation;
using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr float TRIGGER_RANGE_X = 48.0f;
constexpr float TRIGGER_ABOVE_Y = 40.0f;
constexpr float TRIGGER_BELOW_Y = 8.0f;
constexpr float FLY_TRIGGER_DELAY_MAX = 0.2f;

constexpr float NEIGHBOR_RANGE = 48.0f;
constexpr float NEIGHBOR_DELAY_MAX = 0.25f;
constexpr float ALERT_INTERVAL = 0.1f;

constexpr float HOP_MIN_DELAY = 0.25f;
constexpr float HOP_DELAY_RANGE = 1.0f;
constexpr float HOP_SPEED = 4.0f;
constexpr float HOP_TARGET_RANGE = 8.0f;
constexpr float HOP_TARGET_OFFSET = -4.0f;
constexpr float HOP_CURVE_HEIGHT = 14.0f;
constexpr float HOP_LAND_SCALE_X = 1.4f;
constexpr float HOP_LAND_SCALE_Y = 0.6f;

constexpr float FLY_SCALE = 1.25f;
constexpr float TAKEOFF_SPEED = 3.0f;
constexpr float TAKEOFF_OFFSET_X = 4.0f;
constexpr float TAKEOFF_OFFSET_Y = -8.0f;
constexpr float FLY_VELOCITY_X = 8.0f;
constexpr float FLY_VELOCITY_Y = -32.0f;
constexpr float FLY_ACCELERATION_X = 64.0f;
constexpr float FLY_ACCELERATION_Y = -128.0f;
constexpr float FLY_SCALE_RECOVERY = 4.0f;
constexpr float FLY_EXIT_MARGIN = 8.0f;

constexpr std::array<Color, 4> COLORS = {
    Color::fromHex(0x89fbff),
    Color::fromHex(0xf0fc6c),
    Color::fromHex(0xf493ff),
    Color::fromHex(0x93baff),
};

float approach(float current, float target, float maxDelta) {
  if (current < target)
    return std::min(current + maxDelta, target);

  return std::max(current - maxDelta, target);
}

float signOf(float value) {
  if (value < 0.0f)
    return -1.0f;
  if (value > 0.0f)
    return 1.0f;
  return 0.0f;
}

} // namespace

FlutterBird::FlutterBird(Level &level, const Vec2 &position)
    : level(level), start(position), previousPosition(position),
      renderPosition(position) {
  this->getTransform().setPosition(position);

  const int seedX = static_cast<int>(position.getX() * 100.0f);
  const int seedY = static_cast<int>(position.getY() * 100.0f);
  std::seed_seq seed{seedX, seedY};
  this->random.seed(seed);
  this->color = COLORS[this->random() % COLORS.size()];

  this->hopDelay = HOP_MIN_DELAY + this->randomFloat(HOP_DELAY_RANGE);
}

void FlutterBird::spawn(Level &level, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(level.getAsset().getX()) + data.x,
      static_cast<float>(level.getAsset().getY()) + data.y};

  FlutterBird &bird = level.spawn<FlutterBird>(level, position);
  bird.setOrder(level.getRenderOrder() + 1);
}

void FlutterBird::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Animation *idle =
      scene->getAssets().load<Animation>("animation/flutterbird/idle.json");
  if (idle != nullptr)
    this->animationPlayer.play(idle);

  this->flyAnimation =
      scene->getAssets().load<Animation>("animation/flutterbird/fly.json");
}

float FlutterBird::randomFloat(float max) {
  std::uniform_real_distribution<float> distribution(0.0f, max);
  return distribution(this->random);
}

void FlutterBird::flyAway(int direction, float delay) {
  if (this->state != State::Idle)
    return;

  this->state = State::Delayed;
  this->flyDirection = direction;
  this->flyDelay = delay;
  this->hopping = false;
}

void FlutterBird::update(float dt) {
  if (this->state == State::Gone)
    return;

  this->previousPosition = {this->getX(), this->getY()};
  this->updateScale(dt);
  this->animationPlayer.update(dt);

  if (this->state == State::Idle) {
    Scene *scene = this->getScene();
    this->updateIdle(dt, scene != nullptr ? scene->findFirst<Player>() : nullptr);
    return;
  }

  if (this->state == State::Delayed) {
    this->flyDelay -= dt;
    if (this->flyDelay <= 0.0f)
      this->startFlyAway();
    return;
  }

  if (this->state == State::Takeoff) {
    this->updateTakeoff(dt);
    return;
  }

  this->updateFling(dt);
}

void FlutterBird::updateScale(float dt) {
  const float step = FLY_SCALE_RECOVERY * dt;
  this->scaleX = approach(this->scaleX, signOf(this->scaleX), step);
  this->scaleY = approach(this->scaleY, 1.0f, step);
}

void FlutterBird::updateIdle(float dt, const Player *player) {
  if (this->hopping) {
    this->hopTime += dt * HOP_SPEED;
    if (this->hopTime >= 1.0f) {
      this->getTransform().setPosition(this->hopTo);
      this->scaleX = signOf(this->scaleX) * HOP_LAND_SCALE_X;
      this->scaleY = HOP_LAND_SCALE_Y;
      this->hopping = false;
      this->hopDelay = HOP_MIN_DELAY + this->randomFloat(HOP_DELAY_RANGE);
      return;
    }

    const Vec2 control =
        (this->hopFrom + this->hopTo) * 0.5f - Vec2{0.0f, HOP_CURVE_HEIGHT};
    const float t = this->hopTime;
    const float inverse = 1.0f - t;
    const Vec2 point = this->hopFrom * (inverse * inverse) +
                       control * (2.0f * inverse * t) + this->hopTo * (t * t);
    this->getTransform().setPosition(point);
    return;
  }

  if (player != nullptr && !player->isDead()) {
    const Vec2 foot = player->getFoot();
    const float offsetX = foot.getX() - this->getX();
    const float offsetY = foot.getY() - this->getY();

    if (std::abs(offsetX) < TRIGGER_RANGE_X && offsetY > -TRIGGER_ABOVE_Y &&
        offsetY < TRIGGER_BELOW_Y) {
      const float direction = this->getX() - foot.getX();
      this->flyAway(direction >= 0.0f ? 1 : -1,
                    this->randomFloat(FLY_TRIGGER_DELAY_MAX));
      return;
    }
  }

  this->hopDelay -= dt;
  if (this->hopDelay > 0.0f)
    return;

  const float targetX = this->start.getX() + HOP_TARGET_OFFSET +
                        this->randomFloat(HOP_TARGET_RANGE);
  this->hopFrom = {this->getX(), this->getY()};
  this->hopTo = {targetX, this->start.getY()};
  this->hopTime = 0.0f;
  this->hopping = true;

  const float targetDirection = targetX - this->getX();
  if (targetDirection != 0.0f)
    this->scaleX = targetDirection > 0.0f ? 1.0f : -1.0f;
}

void FlutterBird::startFlyAway() {
  if (this->flyAnimation != nullptr)
    this->animationPlayer.play(this->flyAnimation);

  this->scaleX = -static_cast<float>(this->flyDirection) * FLY_SCALE;
  this->scaleY = FLY_SCALE;

  this->takeoffFrom = {this->getX(), this->getY()};
  this->takeoffTo =
      this->takeoffFrom +
      Vec2{static_cast<float>(this->flyDirection) * TAKEOFF_OFFSET_X,
           TAKEOFF_OFFSET_Y};
  this->takeoffTime = 0.0f;
  this->state = State::Takeoff;
}

void FlutterBird::updateTakeoff(float dt) {
  this->takeoffTime += dt * TAKEOFF_SPEED;
  if (this->takeoffTime >= 1.0f) {
    this->getTransform().setPosition(this->takeoffTo);
    this->scaleX = -this->scaleX;
    this->velocity = {static_cast<float>(this->flyDirection) * FLY_VELOCITY_X,
                      FLY_VELOCITY_Y};
    this->alertTimer = 0.0f;
    this->state = State::Fling;
    return;
  }

  const Vec2 point =
      this->takeoffFrom + (this->takeoffTo - this->takeoffFrom) *
                              Easing::cubicOut(this->takeoffTime);
  this->getTransform().setPosition(point);
}

void FlutterBird::updateFling(float dt) {
  const float direction = static_cast<float>(this->flyDirection);
  const Vec2 acceleration{direction * FLY_ACCELERATION_X, FLY_ACCELERATION_Y};
  this->velocity += acceleration * dt;

  const Vec2 position{this->getX(), this->getY()};
  const Vec2 next = position + this->velocity * dt;
  this->getTransform().setPosition(next);

  if (next.getY() + FLY_EXIT_MARGIN <=
      static_cast<float>(this->level.getAsset().getY())) {
    this->state = State::Gone;
    return;
  }

  this->alertTimer += dt;
  if (this->alertTimer < ALERT_INTERVAL)
    return;

  this->alertTimer -= ALERT_INTERVAL;
  this->alertNearbyBirds();
}

void FlutterBird::alertNearbyBirds() {
  for (FlutterBird *other :
       this->level.getEntities<FlutterBird>()) {
    if (other == this || other->state != State::Idle)
      continue;

    if (std::abs(other->getX() - this->getX()) >= NEIGHBOR_RANGE)
      continue;

    if (std::abs(other->getY() - this->getY()) >= NEIGHBOR_RANGE)
      continue;

    other->flyAway(this->flyDirection, this->randomFloat(NEIGHBOR_DELAY_MAX));
  }
}

void FlutterBird::present(float alpha) {
  if (this->state == State::Gone)
    return;

  const Vec2 current{this->getX(), this->getY()};
  this->renderPosition =
      this->previousPosition + (current - this->previousPosition) * alpha;
}

void FlutterBird::draw(Canvas2D &canvas) {
  if (this->state == State::Gone)
    return;

  const Frame *frame = this->animationPlayer.getCurrentFrame();
  if (frame == nullptr)
    return;

  const Subtexture subtexture = frame->getSubtexture();
  const int depth = static_cast<int>(this->state == State::Fling
                                         ? GameDepth::FlutterBirdFlying
                                         : GameDepth::FlutterBird);

  const float scaleX = this->scaleX;
  const float scaleY = this->scaleY;
  if (scaleX != 1.0f || scaleY != 1.0f)
    canvas.push(std::floor(this->renderPosition.getX()) * (1.0f - scaleX),
                this->renderPosition.getY() * (1.0f - scaleY), scaleX, scaleY);

  canvas.draw(subtexture,
              this->renderPosition.getX() - subtexture.getSourceWidth() * 0.5f,
              this->renderPosition.getY() - subtexture.getSourceHeight(),
              this->color, depth);

  if (scaleX != 1.0f || scaleY != 1.0f)
    canvas.pop();
}

} // namespace celeste::game
