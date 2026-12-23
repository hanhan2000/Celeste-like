#include "game/entity/obstacle/zip_mover.h"

#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_manager.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr const char *ZIP_ATLAS = "atlases/Gameplay0/index.json";
constexpr const char *ZIP_TOUCH_SOUND = "audio/sfx/general/zipmover_touch.ogg";
constexpr const char *ZIP_IMPACT_SOUND =
    "audio/sfx/general/zipmover_impact.ogg";
constexpr const char *ZIP_RETURN_SOUND =
    "audio/sfx/general/zipmover_return.ogg";

constexpr float WINDUP_SECONDS = 0.1f;
constexpr float ARRIVAL_SHAKE_SECONDS = 0.2f;
constexpr float WAIT_SECONDS = 0.5f;
constexpr float SINE_TO_TARGET_SPEED = 2.0f;
constexpr float SINE_TO_START_SPEED = 0.5f;
constexpr float ARRIVAL_TOLERANCE = 0.01f;

constexpr float COG_MARGIN = 4.0f;
constexpr float COG_SPACING = 8.0f;
constexpr float COG_EDGE_CROP = 2.0f;
constexpr float COG_PHASE_STEP = 1.0471976f;
constexpr float COG_VALUE_SCALE = 12.5663706f;
constexpr float QUARTER_TURN = 1.5707964f;

constexpr float ROPE_OFFSET_A = 3.0f;
constexpr float ROPE_OFFSET_B = -4.0f;
constexpr float ROPE_TICK_STEP = 4.0f;
constexpr float ROPE_TICK_SCROLL = 25.1327412f;

constexpr int ZIP_PATH_DEPTH = 5000;
constexpr int ZIP_BODY_DEPTH = -9999;

constexpr Color ROPE_COLOR = Color::fromHex(0x663931);
constexpr Color ROPE_LIGHT_COLOR = Color::fromHex(0x9b6157);
constexpr Color SHADOW_COLOR = Color::fromHex(0x000000);

} // namespace

ZipMover::ZipMover(const Vec2 &position, const Vec2 &target, float width,
                   float height)
    : SolidBlock(position, width, height, "3"), startPosition(position),
      targetPosition(target) {
  this->body->setPusher(true);
  this->renderPosition = position;
}

float ZipMover::sineIn(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return 1.0f - std::cos(t * 1.5707963f);
}

float ZipMover::mod(float value, float modulus) {
  return std::fmod(std::fmod(value, modulus) + modulus, modulus);
}

void ZipMover::spawn(Room &room, const EntityData &data) {
  if (data.nodes.empty())
    return;

  const Vec2 offset{static_cast<float>(room.getAsset().getX()),
                    static_cast<float>(room.getAsset().getY())};
  const Vec2 position = offset + Vec2{data.x, data.y};
  const Vec2 target = offset + Vec2{data.nodes.front().x, data.nodes.front().y};

  ZipMover &mover =
      room.spawn<ZipMover>(position, target, data.width, data.height);
  mover.setOrder(room.getRenderOrder() + 9000);
}

void ZipMover::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  TextureAtlas *atlas = scene->getAssets().load<TextureAtlas>(ZIP_ATLAS);
  if (atlas == nullptr)
    return;

  if (const Subtexture *block = atlas->get("objects/zipmover/block")) {
    for (int row = 0; row < 3; ++row)
      for (int col = 0; col < 3; ++col)
        this->edges[static_cast<std::size_t>(row * 3 + col)] =
            Subtexture(block->getTexture(), 8.0f, 8.0f, 8.0f, 8.0f,
                       block->getX() + static_cast<float>(col) * 8.0f,
                       block->getY() + static_cast<float>(row) * 8.0f);
  }

  for (int i = 0; i < 12; ++i) {
    const std::string name =
        (i < 10 ? "objects/zipmover/innercog0" : "objects/zipmover/innercog") +
        std::to_string(i);
    if (const Subtexture *frame = atlas->get(name))
      this->cogs.push_back(*frame);
  }

  if (const Subtexture *cog = atlas->get("objects/zipmover/cog"))
    this->pathCog = *cog;

  for (int i = 0; i < 4; ++i) {
    const std::string name =
        std::string("objects/zipmover/light0") + static_cast<char>('0' + i);
    if (const Subtexture *frame = atlas->get(name))
      this->lights[static_cast<std::size_t>(i)] = *frame;
  }
}

void ZipMover::checkTrigger(Player &player) { this->player = &player; }

void ZipMover::onDetach() { this->stopSounds(); }

audio::AudioHandle ZipMover::playSound(const char *path) const {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return audio::INVALID_AUDIO_HANDLE;
  return playSfx(*scene, path);
}

void ZipMover::stopSound(audio::AudioHandle &handle) {
  if (handle == audio::INVALID_AUDIO_HANDLE)
    return;

  Scene *scene = this->getScene();
  audio::AudioManager *audio =
      scene != nullptr ? scene->getService<audio::AudioManager>() : nullptr;
  if (audio != nullptr)
    audio->stop(handle);

  handle = audio::INVALID_AUDIO_HANDLE;
}

void ZipMover::stopSounds() {
  this->stopSound(this->touchSound);
  this->stopSound(this->impactSound);
  this->stopSound(this->returnSound);
}

bool ZipMover::hasReached(const Vec2 &destination) const {
  return (destination - this->body->getPosition()).length() <=
         ARRIVAL_TOLERANCE;
}

bool ZipMover::hasPlayerClimbingSide(const Player &player) const {
  if (!player.isClimbing())
    return false;

  const AABB2D block = this->body->getBounds();
  const AABB2D bounds = player.getBody()->getBounds();
  const bool vertical = bounds.max.getY() > block.min.getY() + 1.0f &&
                        bounds.min.getY() < block.max.getY() - 1.0f;
  const bool onLeft = player.getDirection() == Direction::RIGHT &&
                      std::fabs(bounds.max.getX() - block.min.getX()) <= 1.0f;
  const bool onRight = player.getDirection() == Direction::LEFT &&
                       std::fabs(bounds.min.getX() - block.max.getX()) <= 1.0f;
  return vertical && (onLeft || onRight);
}

void ZipMover::startShaking(float duration) {
  this->shakeTimer = duration;
  this->updateShake(0.0f);
}

void ZipMover::updateShake(float dt) {
  if (this->shakeTimer <= 0.0f) {
    this->shakeOffset = {};
    return;
  }

  std::uniform_real_distribution<float> chance(0.0f, 1.0f);
  const auto pick = [this, &chance]() {
    if (chance(this->random) < 0.5f)
      return 0.0f;
    return chance(this->random) < 0.5f ? -1.0f : 1.0f;
  };

  this->shakeOffset = {pick(), pick()};
  this->shakeTimer -= dt;

  if (this->shakeTimer <= 0.0f) {
    this->shakeTimer = 0.0f;
    this->shakeOffset = {};
  }
}

void ZipMover::update(float dt) {
  this->updateShake(dt);

  switch (this->state) {
  case State::Idle:
    this->body->getVelocity() = {};
    if (this->player == nullptr || this->player->isDead() ||
        (!this->hasPlayerRider(*this->player) &&
         !this->hasPlayerClimbingSide(*this->player)))
      break;

    this->state = State::TriggerShaking;
    this->waitTimer = WINDUP_SECONDS;
    this->startShaking(WINDUP_SECONDS);
    this->touchSound = this->playSound(ZIP_TOUCH_SOUND);
    break;
  case State::TriggerShaking:
    this->body->getVelocity() = {};
    this->waitTimer -= dt;
    if (this->waitTimer > 0.0f)
      break;

    this->state = State::MovingToTarget;
    this->progress = 0.0f;
    this->percent = 0.0f;
    this->lightFrame = 3;
    break;
  case State::MovingToTarget: {
    if (this->hasReached(this->targetPosition)) {
      this->body->getVelocity() = {};
      this->progress = 1.0f;
      this->percent = 1.0f;
      this->state = State::WaitingAtTarget;
      this->waitTimer = WAIT_SECONDS;
      this->startShaking(ARRIVAL_SHAKE_SECONDS);
      this->impactSound = this->playSound(ZIP_IMPACT_SOUND);
      break;
    }

    this->progress = std::min(1.0f, this->progress + SINE_TO_TARGET_SPEED * dt);
    this->percent = ZipMover::sineIn(this->progress);
    const Vec2 destination =
        this->startPosition +
        (this->targetPosition - this->startPosition) * this->percent;
    this->body->getVelocity() =
        (destination - this->body->getPosition()) * (1.0f / dt);
    break;
  }
  case State::WaitingAtTarget:
    this->body->getVelocity() = {};
    this->waitTimer -= dt;
    if (this->waitTimer > 0.0f)
      break;

    this->state = State::MovingToStart;
    this->progress = 0.0f;
    this->percent = 1.0f;
    this->lightFrame = 2;
    this->returnSound = this->playSound(ZIP_RETURN_SOUND);
    break;
  case State::MovingToStart: {
    if (this->hasReached(this->startPosition)) {
      this->body->getVelocity() = {};
      this->progress = 1.0f;
      this->percent = 0.0f;
      this->state = State::WaitingAtStart;
      this->waitTimer = WAIT_SECONDS;
      this->startShaking(ARRIVAL_SHAKE_SECONDS);
      this->lightFrame = 1;
      break;
    }

    this->progress = std::min(1.0f, this->progress + SINE_TO_START_SPEED * dt);
    const float amount = ZipMover::sineIn(this->progress);
    this->percent = 1.0f - amount;
    const Vec2 destination =
        this->targetPosition +
        (this->startPosition - this->targetPosition) * amount;
    this->body->getVelocity() =
        (destination - this->body->getPosition()) * (1.0f / dt);
    break;
  }
  case State::WaitingAtStart:
    this->body->getVelocity() = {};
    this->waitTimer -= dt;
    if (this->waitTimer <= 0.0f)
      this->state = State::Idle;
    break;
  }
}

void ZipMover::drawPathCogs(Canvas2D &canvas, const Vec2 &offset, bool shadow,
                            int depth) const {
  const Vec2 size = this->body->getBoundsSize();
  const Vec2 half = size * 0.5f;
  const Vec2 from = this->startPosition + half;
  const Vec2 to = this->targetPosition + half;
  const Vec2 delta = to - from;
  const float length = delta.length();
  if (length <= 0.001f)
    return;

  const Vec2 direction = delta * (1.0f / length);
  const Vec2 perpendicular{-direction.getY(), direction.getX()};
  const Vec2 ropeOffsetA = perpendicular * ROPE_OFFSET_A;
  const Vec2 ropeOffsetB = perpendicular * ROPE_OFFSET_B;
  const Vec2 shiftedFrom = from + offset;
  const Vec2 shiftedTo = to + offset;

  const Color ropeColor = shadow ? SHADOW_COLOR : ROPE_COLOR;
  const Color tickColor = shadow ? SHADOW_COLOR : ROPE_LIGHT_COLOR;
  const Color cogColor = shadow ? SHADOW_COLOR : Color::WHITE;

  const auto drawRope = [&](const Vec2 &ropeOffset) {
    canvas.drawLine(shiftedFrom.getX() + ropeOffset.getX(),
                    shiftedFrom.getY() + ropeOffset.getY(),
                    shiftedTo.getX() + ropeOffset.getX(),
                    shiftedTo.getY() + ropeOffset.getY(), 1.0f, ropeColor,
                    depth);
  };
  drawRope(ropeOffsetA);
  drawRope(ropeOffsetB);

  const float start =
      ROPE_TICK_STEP -
      std::fmod(this->percent * ROPE_TICK_SCROLL, ROPE_TICK_STEP);
  for (float at = start; at < length; at += ROPE_TICK_STEP) {
    const Vec2 first =
        from + ropeOffsetA + perpendicular + direction * at + offset;
    const Vec2 second = to + ropeOffsetB - direction * at + offset;

    canvas.drawLine(
        first.getX(), first.getY(), first.getX() + direction.getX() * 2.0f,
        first.getY() + direction.getY() * 2.0f, 1.0f, tickColor, depth);
    canvas.drawLine(
        second.getX(), second.getY(), second.getX() - direction.getX() * 2.0f,
        second.getY() - direction.getY() * 2.0f, 1.0f, tickColor, depth);
  }

  if (this->pathCog.isEmpty())
    return;

  const float rotation = this->percent * 3.1415927f * 2.0f;
  canvas.drawRotated(this->pathCog, shiftedFrom.getX(), shiftedFrom.getY(),
                     rotation, cogColor, depth);
  canvas.drawRotated(this->pathCog, shiftedTo.getX(), shiftedTo.getY(),
                     rotation, cogColor, depth);
}

void ZipMover::drawInnerCogs(Canvas2D &canvas, const Vec2 &position) const {
  if (this->cogs.empty())
    return;

  const Vec2 size = this->body->getBoundsSize();
  const int count = static_cast<int>(this->cogs.size());

  int sign = 1;
  float phase = 0.0f;

  for (float y = COG_MARGIN; y <= size.getY() - COG_MARGIN; y += COG_SPACING) {
    const int rowSign = sign;

    for (float x = COG_MARGIN; x <= size.getX() - COG_MARGIN;
         x += COG_SPACING) {
      const float value =
          (phase + static_cast<float>(sign) * this->percent * COG_VALUE_SCALE) /
          QUARTER_TURN;
      const int index =
          std::min(count - 1, static_cast<int>(ZipMover::mod(value, 1.0f) *
                                               static_cast<float>(count)));
      const Subtexture &frame = this->cogs[static_cast<std::size_t>(index)];

      float rx = 0.0f;
      float ry = 0.0f;
      float rw = frame.getSourceWidth();
      float rh = frame.getSourceHeight();
      float shiftX = 0.0f;
      float shiftY = 0.0f;

      if (x <= COG_MARGIN) {
        shiftX = COG_EDGE_CROP;
        rx = COG_EDGE_CROP;
        rw -= COG_EDGE_CROP;
      } else if (x >= size.getX() - COG_MARGIN) {
        shiftX = -COG_EDGE_CROP;
        rw -= COG_EDGE_CROP;
      }

      if (y <= COG_MARGIN) {
        shiftY = COG_EDGE_CROP;
        ry = COG_EDGE_CROP;
        rh -= COG_EDGE_CROP;
      } else if (y >= size.getY() - COG_MARGIN) {
        shiftY = -COG_EDGE_CROP;
        rh -= COG_EDGE_CROP;
      }

      const float compactX = frame.getX();
      const float compactY = frame.getY();
      const float compactWidth = frame.getWidth();
      const float compactHeight = frame.getHeight();
      const float drawOffsetX = frame.getOffsetX();
      const float drawOffsetY = frame.getOffsetY();

      const float rawLeft = compactX - drawOffsetX + rx;
      const float rawTop = compactY - drawOffsetY + ry;
      const float left = std::clamp(rawLeft, compactX, compactX + compactWidth);
      const float top = std::clamp(rawTop, compactY, compactY + compactHeight);
      const float clippedWidth = std::max(
          0.0f, std::min(rawLeft + rw, compactX + compactWidth) - left);
      const float clippedHeight =
          std::max(0.0f, std::min(rawTop + rh, compactY + compactHeight) - top);

      if (clippedWidth <= 0.0f || clippedHeight <= 0.0f) {
        sign = -sign;
        phase += COG_PHASE_STEP;
        continue;
      }

      Texture *texture = frame.getTexture();
      if (texture == nullptr) {
        sign = -sign;
        phase += COG_PHASE_STEP;
        continue;
      }

      const float newDrawOffsetX = -std::min(rx - drawOffsetX, 0.0f);
      const float newDrawOffsetY = -std::min(ry - drawOffsetY, 0.0f);
      const float centerX = position.getX() + x;
      const float centerY = position.getY() + y;
      const float destinationX =
          centerX + shiftX - (rw * 0.5f - newDrawOffsetX);
      const float destinationY =
          centerY + shiftY - (rh * 0.5f - newDrawOffsetY);

      const float textureWidth = static_cast<float>(texture->getWidth());
      const float textureHeight = static_cast<float>(texture->getHeight());
      const Color color = Color::WHITE.withAlpha(sign < 0 ? 0.5f : 1.0f);

      canvas.drawRegion(*texture, destinationX, destinationY, clippedWidth,
                        clippedHeight, left / textureWidth, top / textureHeight,
                        (left + clippedWidth) / textureWidth,
                        (top + clippedHeight) / textureHeight, color,
                        ZIP_BODY_DEPTH);

      sign = -sign;
      phase += COG_PHASE_STEP;
    }

    if (rowSign == sign)
      sign = -sign;
  }
}

void ZipMover::draw(Canvas2D &canvas) {
  const Vec2 size = this->body->getBoundsSize();
  const Vec2 position = this->renderPosition + this->shakeOffset;

  this->drawPathCogs(canvas, {0.0f, 1.0f}, true, ZIP_PATH_DEPTH);
  this->drawPathCogs(canvas, {}, false, ZIP_PATH_DEPTH);

  canvas.drawRect(position.getX() - 1.0f, position.getY() - 1.0f,
                  size.getX() + 2.0f, size.getY() + 2.0f, SHADOW_COLOR,
                  ZIP_PATH_DEPTH);

  canvas.drawRect(position.getX() + 1.0f, position.getY() + 1.0f,
                  size.getX() - 2.0f, size.getY() - 2.0f, SHADOW_COLOR,
                  ZIP_BODY_DEPTH);

  this->drawInnerCogs(canvas, position);

  const int cols = std::max(1, static_cast<int>(size.getX() / 8.0f));
  const int rows = std::max(1, static_cast<int>(size.getY() / 8.0f));
  for (int col = 0; col < cols; ++col) {
    for (int row = 0; row < rows; ++row) {
      const int edgeX = col == 0 ? 0 : (col == cols - 1 ? 2 : 1);
      const int edgeY = row == 0 ? 0 : (row == rows - 1 ? 2 : 1);
      if (edgeX == 1 && edgeY == 1)
        continue;

      const Subtexture &frame =
          this->edges[static_cast<std::size_t>(edgeY * 3 + edgeX)];
      if (frame.isEmpty())
        continue;

      canvas.draw(frame, position.getX() + static_cast<float>(col) * 8.0f,
                  position.getY() + static_cast<float>(row) * 8.0f,
                  Color::WHITE, ZIP_BODY_DEPTH);
    }
  }

  const int frameIndex = std::clamp(this->lightFrame, 0, 3);
  const Subtexture &light = this->lights[static_cast<std::size_t>(frameIndex)];
  if (!light.isEmpty()) {
    canvas.draw(light,
                position.getX() + size.getX() * 0.5f -
                    light.getSourceWidth() * 0.5f,
                position.getY(), Color::WHITE, ZIP_BODY_DEPTH);
  }
}

} // namespace celeste::game
