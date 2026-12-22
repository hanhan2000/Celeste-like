#include "game/entity/obstacle/spikes.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/physics/body2d.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/player.h"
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
    : direction(direction), position(position), size(size) {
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

bool Spikes::hits(const Player &player) const {
  const AABB2D bounds = player.getBody()->getBounds();
  float left = this->position.getX();
  float top = this->position.getY();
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

  return bounds.min.getX() < right && bounds.max.getX() > left &&
         bounds.min.getY() < bottom && bounds.max.getY() > top;
}

void Spikes::checkTrigger(Player &player) {
  if (player.isDead() || !this->hits(player))
    return;

  player.die();
}

void Spikes::draw(Canvas2D &canvas) {
  if (this->frames.empty())
    return;

  const Subtexture &frame = this->frames.front();
  const float sourceWidth = frame.getSourceWidth();
  const float sourceHeight = frame.getSourceHeight();
  const int count = std::max(1, static_cast<int>(this->size / 8.0f));

  for (int i = 0; i < count; ++i) {
    float x = this->position.getX();
    float y = this->position.getY();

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
