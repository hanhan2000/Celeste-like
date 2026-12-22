#include "game/entity/obstacle/zip_mover.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/sfx.h"
#include "game/entity/player.h"
#include "game/map/room.h"
#include "game/render/depth.h"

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
constexpr const char *ZIP_TOUCH_SOUND =
    "audio/sfx/general/zipmover_touch.ogg";
constexpr const char *ZIP_IMPACT_SOUND =
    "audio/sfx/general/zipmover_impact.ogg";
constexpr const char *ZIP_RETURN_SOUND =
    "audio/sfx/general/zipmover_return.ogg";

constexpr float SINE_TO_TARGET_SPEED = 2.0f;
constexpr float SINE_TO_START_SPEED = 0.5f;
constexpr float WAIT_SECONDS = 0.5f;

} // namespace

ZipMover::ZipMover(const Vec2 &position, const Vec2 &target, float width,
                   float height)
    : SolidBlock(position, width, height, "3"), startPosition(position),
      targetPosition(target), currentPosition(position) {
  this->renderPosition = position;
}

float ZipMover::sineIn(float t) {
  t = std::clamp(t, 0.0f, 1.0f);
  return 1.0f - std::cos(t * 1.5707963f);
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

  TextureAtlas *atlas =
      scene->getAssets().load<TextureAtlas>(ZIP_ATLAS);
  if (atlas == nullptr)
    return;

  const Subtexture *block = atlas->get("objects/zipmover/block");
  if (block != nullptr) {
    for (int row = 0; row < 3; ++row)
      for (int col = 0; col < 3; ++col)
        this->edges[static_cast<std::size_t>(row * 3 + col)] = Subtexture(
            block->getTexture(), 8.0f, 8.0f, 8.0f, 8.0f,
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

  for (int i = 0; i < 4; ++i) {
    const std::string name =
        std::string("objects/zipmover/light0") + static_cast<char>('0' + i);
    if (const Subtexture *frame = atlas->get(name))
      this->lights[static_cast<std::size_t>(i)] = *frame;
  }
}

bool ZipMover::isRider(const Player &rider) const {
  return this->hasPlayerRider(rider);
}

void ZipMover::moveTo(const Vec2 &position, bool carryRider) {
  const Vec2 delta = position - this->currentPosition;
  if (carryRider && this->player != nullptr && !this->player->isDead() &&
      this->isRider(*this->player)) {
    Body2D *body = this->player->getBody();
    body->setPosition(body->getPosition() + delta);
  }

  this->currentPosition = position;
  this->body->setPosition(position);
}

void ZipMover::checkTrigger(Player &player) {
  this->player = &player;
}

void ZipMover::update(float dt) {
  switch (this->state) {
  case State::Idle: {
    if (this->player == nullptr || this->player->isDead() ||
        !this->isRider(*this->player))
      break;

    this->state = State::MovingToTarget;
    this->progress = 0.0f;
    this->elapsed = 0.0f;
    if (this->getScene() != nullptr)
      playSfx(*this->getScene(), ZIP_TOUCH_SOUND);
    break;
  }
  case State::MovingToTarget: {
    this->progress =
        std::min(1.0f, this->progress + SINE_TO_TARGET_SPEED * dt);
    this->elapsed += dt;
    const Vec2 next = this->startPosition +
                      (this->targetPosition - this->startPosition) *
                          ZipMover::sineIn(this->progress);
    this->moveTo(next, true);
    if (this->progress < 1.0f)
      break;

    this->state = State::WaitingAtTarget;
    this->waitTimer = WAIT_SECONDS;
    if (this->getScene() != nullptr)
      playSfx(*this->getScene(), ZIP_IMPACT_SOUND);
    break;
  }
  case State::WaitingAtTarget:
    this->elapsed += dt;
    this->waitTimer -= dt;
    if (this->waitTimer > 0.0f)
      break;
    this->state = State::MovingToStart;
    this->progress = 0.0f;
    if (this->getScene() != nullptr)
      playSfx(*this->getScene(), ZIP_RETURN_SOUND);
    break;
  case State::MovingToStart: {
    this->progress =
        std::min(1.0f, this->progress + SINE_TO_START_SPEED * dt);
    this->elapsed += dt;
    const float amount = ZipMover::sineIn(this->progress);
    const Vec2 next =
        this->targetPosition +
        (this->startPosition - this->targetPosition) * amount;
    this->moveTo(next, true);
    if (this->progress < 1.0f)
      break;

    this->state = State::WaitingAtStart;
    this->waitTimer = WAIT_SECONDS;
    break;
  }
  case State::WaitingAtStart:
    this->elapsed += dt;
    this->waitTimer -= dt;
    if (this->waitTimer <= 0.0f)
      this->state = State::Idle;
    break;
  }
}

void ZipMover::draw(Canvas2D &canvas) {
  const Vec2 half = {this->body->getBoundsSize().getX() * 0.5f,
                     this->body->getBoundsSize().getY() * 0.5f};
  const Vec2 from = this->startPosition + half;
  const Vec2 to = this->targetPosition + half;
  const Vec2 direction = this->targetPosition - this->startPosition;
  const float length = direction.length();
  if (length > 0.001f) {
    const Vec2 unit = direction * (1.0f / length);
    const Vec2 normal{-unit.getY(), unit.getX()};
    const Color rope = Color::fromHex(0x663931);
    const Color ropeLight = Color::fromHex(0x9b6157);
    for (float offset : {-4.0f, 3.0f}) {
      const Vec2 shift = normal * offset;
      canvas.drawLine(from.getX() + shift.getX(), from.getY() + shift.getY(),
                      to.getX() + shift.getX(), to.getY() + shift.getY(), 1.0f,
                      rope, 5000);
    }
    for (float at = 0.0f; at < length; at += 8.0f) {
      const Vec2 point = from + unit * at;
      canvas.drawLine(point.getX(), point.getY(), point.getX() + unit.getX() * 2.0f,
                      point.getY() + unit.getY() * 2.0f, 1.0f, ropeLight, 5000);
    }
  }

  const int depth = -9999;
  const Vec2 size = this->body->getBoundsSize();
  canvas.drawRect(this->renderPosition.getX() + 1.0f,
                  this->renderPosition.getY() + 1.0f, size.getX() - 2.0f,
                  size.getY() - 2.0f, Color::fromHex(0x1e1e1e), depth);

  const int cols = std::max(1, static_cast<int>(size.getX() / 8.0f));
  const int rows = std::max(1, static_cast<int>(size.getY() / 8.0f));
  for (int row = 0; row < rows; ++row) {
    for (int col = 0; col < cols; ++col) {
      const int edgeX = col == 0 ? 0 : (col == cols - 1 ? 2 : 1);
      const int edgeY = row == 0 ? 0 : (row == rows - 1 ? 2 : 1);
      if (edgeX == 1 && edgeY == 1)
        continue;

      const Subtexture &frame =
          this->edges[static_cast<std::size_t>(edgeY * 3 + edgeX)];
      if (frame.isEmpty())
        continue;
      canvas.draw(
          frame,
          this->renderPosition.getX() + static_cast<float>(col) * 8.0f,
          this->renderPosition.getY() + static_cast<float>(row) * 8.0f,
          Color::WHITE, depth);
    }
  }

  if (!this->cogs.empty()) {
    const int frameIndex = static_cast<int>(this->elapsed * 20.0f) %
                           static_cast<int>(this->cogs.size());
    const Subtexture &cog = this->cogs[static_cast<std::size_t>(frameIndex)];
    for (float y = 4.0f; y <= size.getY() - 4.0f; y += 8.0f) {
      for (float x = 4.0f; x <= size.getX() - 4.0f; x += 8.0f) {
        canvas.draw(cog,
                    this->renderPosition.getX() + x -
                        cog.getSourceWidth() * 0.5f,
                    this->renderPosition.getY() + y -
                        cog.getSourceHeight() * 0.5f,
                    Color::WHITE, depth + 1);
      }
    }
  }

  int lightFrame = 1;
  if (this->state == State::MovingToTarget)
    lightFrame = 3;
  else if (this->state == State::MovingToStart ||
           this->state == State::WaitingAtStart)
    lightFrame = 2;
  const Subtexture &light = this->lights[static_cast<std::size_t>(lightFrame)];
  if (!light.isEmpty()) {
    canvas.draw(light,
                this->renderPosition.getX() + size.getX() * 0.5f -
                    light.getSourceWidth() * 0.5f,
                this->renderPosition.getY(), Color::WHITE, depth + 2);
  }
}

} // namespace celeste::game
