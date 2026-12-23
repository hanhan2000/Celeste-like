#include "game/entity/obstacle/spikes.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/physics/body2d.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/player/player.h"
#include "game/entity/obstacle/platform.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;

namespace {

constexpr const char *SPIKE_ATLAS = "atlases/Gameplay0/index.json";

const char *directionName(Spikes::Direction direction) {
  switch (direction) {
  case Spikes::Direction::Up:
    return "up";
  case Spikes::Direction::Down:
    return "down";
  case Spikes::Direction::Left:
    return "left";
  case Spikes::Direction::Right:
    return "right";
  }

  return "up";
}

} // namespace

Spikes::Spikes(const Vec2 &position, float size, Direction direction,
               const TextureAtlas &atlas)
    : direction(direction), position(position), renderPosition(position),
      size(size) {
  const std::string prefix =
      std::string("danger/spikes/default_") + directionName(direction);

  const Subtexture *frame = atlas.get(prefix + "00");
  if (frame != nullptr) {
    this->frames.push_back(*frame);
    return;
  }

  for (int i = 0; i < 4; ++i) {
    frame = atlas.get(prefix + std::to_string(i) + "0");
    if (frame != nullptr) {
      this->frames.push_back(*frame);
      return;
    }
  }
}

void Spikes::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  Direction direction = Direction::Up;
  if (data.name == "spikesDown")
    direction = Direction::Down;
  else if (data.name == "spikesLeft")
    direction = Direction::Left;
  else if (data.name == "spikesRight")
    direction = Direction::Right;

  const float size =
      direction == Direction::Up || direction == Direction::Down
          ? data.width
          : data.height;

  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(SPIKE_ATLAS);
  if (atlas == nullptr)
    return;

  Spikes &spikes = room.spawn<Spikes>(position, size, direction, *atlas);
  spikes.setOrder(room.getRenderOrder() + 9000);
}

AABB2D Spikes::getBoundsAt(const Vec2 &position) const {
  float left = position.getX();
  float top = position.getY();
  float right = left + this->size;
  float bottom = top;

  switch (this->direction) {
  case Direction::Up:
    top -= 3.0f;
    break;
  case Direction::Down:
    bottom += 3.0f;
    break;
  case Direction::Left:
    left -= 3.0f;
    right = left + 3.0f;
    bottom = top + this->size;
    break;
  case Direction::Right:
    right = left + 3.0f;
    bottom = top + this->size;
    break;
  }

  return AABB2D{{left, top}, {right, bottom}};
}

Vec2 Spikes::currentPosition() const {
  if (this->platform == nullptr)
    return this->position;

  return this->platform->getSolidBody()->getPosition() + this->platformOffset;
}

bool Spikes::riding(const Platform &platform) const {
  const Body2D *body = platform.getSolidBody();
  if (body == nullptr)
    return false;

  Vec2 offset{};
  switch (this->direction) {
  case Direction::Up:
    offset = {0.0f, 1.0f};
    break;
  case Direction::Down:
    offset = {0.0f, -1.0f};
    break;
  case Direction::Left:
    offset = {1.0f, 0.0f};
    break;
  case Direction::Right:
    offset = {-1.0f, 0.0f};
    break;
  }

  AABB2D probe = this->getBoundsAt(this->position);
  probe.min += offset;
  probe.max += offset;
  return probe.overlaps(body->getBounds());
}

bool Spikes::isActive() const {
  if (this->platform == nullptr)
    return true;

  return this->platform->getSolidBody()->isEnabled();
}

void Spikes::attachToPlatform(Room &room) {
  if (this->platform != nullptr)
    return;

  for (const Platform *candidate : room.getEntities<Platform>()) {
    if (!this->riding(*candidate))
      continue;

    this->platform = candidate;
    this->platformOffset =
        this->position - candidate->getSolidBody()->getPosition();
    return;
  }
}

bool Spikes::isAttachedTo(const Platform &platform) const {
  return this->platform == &platform;
}

bool Spikes::hits(const Player &player) const {
  return player.getBody()->getBounds().overlaps(
      this->getBoundsAt(this->currentPosition()));
}

void Spikes::checkTrigger(Player &player) {
  if (player.isDead() || !this->isActive() || !this->hits(player))
    return;

  player.die();
}

void Spikes::present(float alpha) {
  if (this->platform == nullptr) {
    this->renderPosition = this->position;
    return;
  }

  this->renderPosition =
      this->platform->getSolidBody()->getRenderPosition(alpha) +
      this->platformOffset + this->platform->getShakeOffset();
}

void Spikes::draw(Canvas2D &canvas) {
  if (this->frames.empty() || !this->isActive())
    return;

  const Subtexture &frame = this->frames.front();
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  const int count = std::max(1, static_cast<int>(this->size / 8.0f));

  for (int i = 0; i < count; ++i) {
    float x = this->renderPosition.getX();
    float y = this->renderPosition.getY();

    switch (this->direction) {
    case Direction::Up:
      x += static_cast<float>(i) * 8.0f;
      y += 1.0f - sourceHeight;
      break;
    case Direction::Down:
      x += static_cast<float>(i) * 8.0f;
      y -= 1.0f;
      break;
    case Direction::Left:
      x += 1.0f - sourceWidth;
      y += static_cast<float>(i) * 8.0f;
      break;
    case Direction::Right:
      x -= 1.0f;
      y += static_cast<float>(i) * 8.0f;
      break;
    }

    canvas.draw(frame, x, y, Color::WHITE,
                static_cast<int>(GameDepth::Lamp) - 1);
  }
}

} // namespace celeste::game
