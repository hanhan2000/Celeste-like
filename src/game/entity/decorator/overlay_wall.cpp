#include "game/entity/decorator/overlay_wall.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/audio/sfx.h"
#include "game/entity/player/player.h"
#include "game/map/room.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr int OVERLAY_WALL_DEPTH = -13000;

} // namespace

OverlayWall::OverlayWall(const Vec2 &position, float width, float height,
                         const std::string &tileType)
    : tileType(tileType.empty() ? '3' : tileType.front()), position(position),
      width(width), height(height) {
  this->getTransform().setPosition(position);
}

void OverlayWall::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Autotiler autotiler;
  if (!autotiler.load(scene->getAssets(), "tilesets/tilesets.json",
                      "foreground"))
    return;

  this->tiles = autotiler.generateBox(
      this->tileType,
      std::max(1, static_cast<int>(std::lround(this->width / 8.0f))),
      std::max(1, static_cast<int>(std::lround(this->height / 8.0f))));
}

void OverlayWall::draw(Canvas2D &canvas) {
  if (this->alpha <= 0.001f)
    return;

  const Color color = Color::WHITE.withAlpha(this->alpha);
  for (int row = 0; row < this->tiles.rows; ++row) {
    for (int col = 0; col < this->tiles.cols; ++col) {
      const Subtexture &tile =
          this->tiles.tiles[static_cast<std::size_t>(row) * this->tiles.cols +
                            col];
      if (tile.isEmpty())
        continue;

      canvas.draw(tile,
                  this->position.getX() + static_cast<float>(col) * 8.0f,
                  this->position.getY() + static_cast<float>(row) * 8.0f,
                  color, OVERLAY_WALL_DEPTH);
    }
  }
}

FakeWall::FakeWall(const Vec2 &position, float width, float height,
                   const std::string &tileType, bool revealSound)
    : OverlayWall(position, width, height, tileType),
      revealSound(revealSound) {}

void FakeWall::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  FakeWall &wall = room.spawn<FakeWall>(
      position, data.width, data.height, data.getString("tiletype", "3"),
      data.getBool("playTransitionReveal"));
  wall.setOrder(room.getRenderOrder() + 9000);
}

void FakeWall::update(float dt) {
  if (this->fading) {
    this->alpha = std::max(0.0f, this->alpha - 2.0f * dt);
    return;
  }

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Player *player = scene->findFirst<Player>();
  if (player == nullptr || player->isDead())
    return;

  const AABB2D bounds = player->getBody()->getBounds();
  const AABB2D wall{
      this->position,
      this->position + Vec2{this->width, this->height},
  };
  if (!bounds.overlaps(wall))
    return;

  this->fading = true;
  if (this->revealSound)
    playSfx(*scene, "audio/sfx/general/secret_revealed.ogg");
}

CoverupWall::CoverupWall(const Vec2 &position, float width, float height,
                         const std::string &tileType)
    : OverlayWall(position, width, height, tileType) {}

void CoverupWall::spawn(Room &room, const EntityData &data) {
  const Vec2 position{
      static_cast<float>(room.getAsset().getX()) + data.x,
      static_cast<float>(room.getAsset().getY()) + data.y};

  CoverupWall &wall = room.spawn<CoverupWall>(
      position, data.width, data.height, data.getString("tiletype", "3"));
  wall.setOrder(room.getRenderOrder() + 9000);
}

} // namespace celeste::game
