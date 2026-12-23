#include "game/entity/obstacle/solid_block.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/body2d.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "game/entity/player/player.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

SolidBlock::SolidBlock(const Vec2 &position, float width, float height,
                       const std::string &tileType)
    : renderPosition(position) {
  this->setTileType(tileType);
  this->body->setMode(BodyMode::Kinematic);
  this->body->getFilter() =
      CollisionFilter{LayerObstacle, LayerWorld | LayerPlayer};
  this->body->setPosition(position);
  this->body->addBoxColliderFromTopLeft({width, height});
}

const Body2D *SolidBlock::getSolidBody() const { return this->body.get(); }

void SolidBlock::setTileType(const std::string &value) {
  this->tileType = value.empty() ? '3' : value.front();
}

void SolidBlock::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  Autotiler autotiler;
  if (!autotiler.load(scene->getAssets(), "tilesets/tilesets.json",
                      "foreground"))
    return;

  const Vec2 size = this->body->getBoundsSize();
  this->tiles = autotiler.generateBox(
      this->tileType,
      std::max(1, static_cast<int>(std::lround(size.getX() / 8.0f))),
      std::max(1, static_cast<int>(std::lround(size.getY() / 8.0f))));
}

bool SolidBlock::hasPlayerRider(const Player &player) const {
  const AABB2D block = this->body->getBounds();
  const AABB2D bounds = player.getBody()->getBounds();

  return std::fabs(bounds.max.getY() - block.min.getY()) <= 1.0f &&
         bounds.max.getX() > block.min.getX() &&
         bounds.min.getX() < block.max.getX();
}

bool SolidBlock::overlapsPlayer(const Player &player) const {
  return this->body->getBounds().overlaps(player.getBody()->getBounds());
}

void SolidBlock::setSolid(bool value) {
  this->solid = value;
  this->body->setEnabled(value);
}

void SolidBlock::present(float alpha) {
  this->renderPosition = this->body->getRenderPosition(alpha);
}

void SolidBlock::draw(Canvas2D &canvas) {
  if (!this->solid)
    return;

  const int depth = static_cast<int>(GameDepth::MapForegroundTerrain);
  for (int row = 0; row < this->tiles.rows; ++row) {
    for (int col = 0; col < this->tiles.cols; ++col) {
      const Subtexture &tile = this->tiles.tiles[static_cast<std::size_t>(row) *
                                                    this->tiles.cols + col];
      if (tile.isEmpty())
        continue;

      canvas.draw(
          tile,
          this->renderPosition.getX() + static_cast<float>(col) * 8.0f,
          this->renderPosition.getY() + static_cast<float>(row) * 8.0f,
          Color::WHITE, depth);
    }
  }
}

} // namespace celeste::game
