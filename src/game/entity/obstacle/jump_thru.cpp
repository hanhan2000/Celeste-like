#include "game/entity/obstacle/jump_thru.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "game/asset/level_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/room.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;

namespace {

constexpr const char *JUMP_THRU_ATLAS = "atlases/Gameplay0/index.json";

} // namespace

JumpThru::JumpThru(const Vec2 &position, float width,
                   const std::string &texture, const TextureAtlas &atlas)
    : position(position), width(width) {
  this->body->setMode(BodyMode::Kinematic);
  this->body->getFilter() = CollisionFilter{LayerObstacle, LayerPlayer};
  this->body->setPosition(position);

  Collider2D &collider =
      this->body->addBoxColliderFromTopLeft({width, 5.0f});
  collider.addInteraction(this->oneWay);

  const Subtexture *frame =
      atlas.get("objects/jumpthru/" + texture);
  if (frame == nullptr)
    return;

  const int columns =
      std::max(1, static_cast<int>(frame->getSourceWidth() / 8.0f));
  const int rows =
      std::max(1, static_cast<int>(frame->getSourceHeight() / 8.0f));
  const int count = std::max(1, static_cast<int>(width / 8.0f));

  this->tiles.reserve(static_cast<std::size_t>(count));
  for (int i = 0; i < count; ++i) {
    int column = 1;
    if (i == 0)
      column = 0;
    else if (i == count - 1)
      column = columns - 1;
    const int row = i % rows;

    this->tiles.emplace_back(
        frame->getTexture(), 8.0f, 8.0f, 8.0f, 8.0f,
        frame->getX() + static_cast<float>(column) * 8.0f,
        frame->getY() + static_cast<float>(row) * 8.0f);
  }
}

void JumpThru::spawn(Room &room, const EntityData &data) {
  if (data.width <= 0.0f)
    return;

  TextureAtlas *atlas =
      room.getScene().getAssets().load<TextureAtlas>(JUMP_THRU_ATLAS);
  if (atlas == nullptr)
    return;

  const std::string texture = data.getString("texture", "wood");
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  JumpThru &jumpThru = room.spawn<JumpThru>(
      position, data.width,
      texture.empty() || texture == "default" ? "wood" : texture, *atlas);
  jumpThru.setOrder(room.getRenderOrder() + 9000);
}

void JumpThru::draw(Canvas2D &canvas) {
  for (std::size_t i = 0; i < this->tiles.size(); ++i) {
    const Subtexture &tile = this->tiles[i];
    if (tile.isEmpty())
      continue;

    canvas.draw(tile, this->position.getX() + static_cast<float>(i) * 8.0f,
                this->position.getY(), Color::WHITE,
                static_cast<int>(GameDepth::Lamp) + 1);
  }
}

} // namespace celeste::game
