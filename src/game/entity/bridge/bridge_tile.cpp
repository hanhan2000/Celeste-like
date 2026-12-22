#include "game/entity/bridge/bridge_tile.h"

#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "game/asset/texture_atlas.h"
#include "game/physics/one_way_platform_interaction.h"
#include "game/physics_layers.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;

namespace {

constexpr float COLLIDER_HEIGHT = 8.0f;
constexpr float IMAGE_TOP = 8.0f;

constexpr float SHAKE_INTERVAL = 0.02f;
constexpr float COLOR_LERP_SPEED = 10.0f;
constexpr float SUPPORT_TARGET_SPEED = 120.0f;
constexpr float SUPPORT_ACCELERATION = 600.0f;
constexpr float BOARD_TARGET_SPEED = 200.0f;
constexpr float BOARD_ACCELERATION = 900.0f;
constexpr float SUPPORT_ROTATION_SPEED = 2.0f;
constexpr float SUPPORT_FALL_OFFSET_SPEED = 16.0f;

constexpr Color BRIDGE_GRAY{0.5f, 0.5f, 0.5f, 1.0f};

float randomRange(std::mt19937 &random, float min, float max) {
  std::uniform_real_distribution<float> distribution(min, max);
  return distribution(random);
}

float approach(float current, float target, float maxDelta) {
  if (current < target)
    return std::min(current + maxDelta, target);

  return std::max(current - maxDelta, target);
}

} // namespace

BridgeTile::BridgeTile(const Vec2 &position, float width, float sourceX,
                       const TextureAtlas &atlas,
                       OneWayPlatformInteraction2D &oneWay, float fallLimitY)
    : position(position), width(width), fallLimitY(fallLimitY) {
  this->body.setMode(BodyMode::Kinematic);
  this->body.getFilter() = CollisionFilter{LayerObstacle, LayerPlayer};
  this->body.setPosition(position);

  Collider2D &collider =
      this->body.addBoxColliderFromTopLeft({width, COLLIDER_HEIGHT});
  collider.addInteraction(oneWay);

  const Subtexture *source = atlas.get("scenery/bridge");
  if (source == nullptr)
    return;

  const auto addPart = [this, source, sourceX](float sliceY, float tileWidth,
                                               float sliceHeight,
                                               bool rotating) {
    const float visibleTop = std::max(sliceY, source->getOffsetY());
    const float visibleBottom = std::min(
        sliceY + sliceHeight, source->getOffsetY() + source->getHeight());
    const float visibleHeight = visibleBottom - visibleTop;
    if (visibleHeight <= 0.0f)
      return;

    Part part;
    part.frame =
        Subtexture(source->getTexture(), tileWidth, visibleHeight, tileWidth,
                   visibleHeight, source->getX() + sourceX,
                   source->getY() + (visibleTop - source->getOffsetY()));
    part.top = visibleTop - IMAGE_TOP;
    part.rotating = rotating;
    this->parts.push_back(part);
  };

  if (this->isSupport()) {
    constexpr float SLICE_HEIGHTS[] = {24.0f, 12.0f, 12.0f, 12.0f};
    float sliceY = 0.0f;
    for (int i = 0; i < 4; i++) {
      addPart(sliceY, 16.0f, SLICE_HEIGHTS[i], i > 0);
      sliceY += SLICE_HEIGHTS[i];
    }
    return;
  }

  addPart(0.0f, 8.0f, 52.0f, false);
}

void BridgeTile::attach(PhysicsWorld2D &world) { this->body.attach(world); }

void BridgeTile::detach() { this->body.detach(); }

bool BridgeTile::isDeckAt(const Vec2 &point) const {
  if (this->state == State::Falling || this->state == State::Gone)
    return false;

  const float x = point.getX() - this->position.getX();
  const float y = point.getY() - this->position.getY();
  return x >= 0.0f && x < this->width && y >= 0.0f &&
         y < COLLIDER_HEIGHT;
}

void BridgeTile::fall(float delay) {
  if (this->state != State::Idle)
    return;

  this->state = State::Shaking;
  this->shakeTimer = delay;
  this->shakeIntervalTimer = 0.0f;
}

bool BridgeTile::update(float dt, std::mt19937 &random) {
  if (this->state == State::Idle || this->state == State::Gone)
    return false;

  if (this->state == State::Shaking) {
    this->shakeTimer -= dt;
    this->shakeIntervalTimer -= dt;
    if (this->shakeIntervalTimer <= 0.0f) {
      this->shakeOffset = {randomRange(random, -1.0f, 1.0f),
                           randomRange(random, -1.0f, 1.0f)};
      this->shakeIntervalTimer = SHAKE_INTERVAL;
    }

    if (this->shakeTimer > 0.0f)
      return false;

    this->state = State::Falling;
    this->body.setEnabled(false);
    return true;
  }

  this->shakeOffset = Vec2{};
  this->colorLerp = std::min(this->colorLerp + COLOR_LERP_SPEED * dt, 1.0f);

  if (this->isSupport()) {
    for (std::size_t i = 1; i < this->parts.size(); i++) {
      const float index = static_cast<float>(i);
      this->parts[i].rotation -=
          ((i % 2 == 0) ? -1.0f : 1.0f) * dt * index * SUPPORT_ROTATION_SPEED;
      this->parts[i].fallOffsetY += index * dt * SUPPORT_FALL_OFFSET_SPEED;
    }
    this->speedY =
        approach(this->speedY, SUPPORT_TARGET_SPEED, SUPPORT_ACCELERATION * dt);
  } else {
    this->speedY =
        approach(this->speedY, BOARD_TARGET_SPEED, BOARD_ACCELERATION * dt);
  }

  this->position.setY(this->position.getY() + this->speedY * dt);
  if (this->position.getY() > this->fallLimitY)
    this->state = State::Gone;

  return false;
}

void BridgeTile::draw(Canvas2D &canvas, int depth) const {
  if (this->state == State::Gone)
    return;

  for (std::size_t i = 0; i < this->parts.size(); i++) {
    const Part &part = this->parts[i];
    const bool first = i == 0;

    if (part.rotating) {
      const float halfHeight = part.frame.getHeight() * 0.5f;
      const float cosine = std::cos(part.rotation);
      const float sine = std::sin(part.rotation);
      const float centerX = this->position.getX() +
                            part.frame.getWidth() * 0.5f - halfHeight * sine;
      const float centerY = this->position.getY() + part.top +
                            part.fallOffsetY + halfHeight * cosine;
      canvas.drawRotated(part.frame, centerX, centerY, part.rotation,
                         Color::WHITE, depth);
      continue;
    }

    const Color color =
        first ? Color::WHITE.lerp(BRIDGE_GRAY, this->colorLerp) : Color::WHITE;
    const float offsetX = first ? this->shakeOffset.getX() : 0.0f;
    const float offsetY = first ? this->shakeOffset.getY() : 0.0f;
    canvas.draw(part.frame, this->position.getX() + offsetX,
                this->position.getY() + part.top + offsetY, color, depth);
  }
}

} // namespace celeste::game
