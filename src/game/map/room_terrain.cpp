#include "game/map/room_terrain.h"

#include "engine/scene/scene.h"
#include "game/asset/level_asset.h"
#include "game/physics_layers.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::scene;

namespace {

struct WorldCell {
  bool covered = false;
  char tile = '0';
};

WorldCell findWorldCell(const LevelAsset &asset,
                        const std::vector<const LevelAsset *> &neighbors,
                        int worldCol, int worldRow) {
  const float cellX = static_cast<float>(worldCol) * 8.0f;
  const float cellY = static_cast<float>(worldRow) * 8.0f;
  WorldCell result;

  auto check = [&](const LevelAsset &source) {
    if (cellX < static_cast<float>(source.getX()) ||
        cellX >= static_cast<float>(source.getX() + source.getWidth()) ||
        cellY < static_cast<float>(source.getY()) ||
        cellY >= static_cast<float>(source.getY() + source.getHeight()))
      return false;

    result.covered = true;

    const int col =
        static_cast<int>((cellX - static_cast<float>(source.getX())) / 8.0f);
    const int row =
        static_cast<int>((cellY - static_cast<float>(source.getY())) / 8.0f);
    const char tile = source.getCell(col, row);
    if (tile == '0')
      return false;

    result.tile = tile;
    return true;
  };

  if (check(asset))
    return result;

  for (const LevelAsset *neighbor : neighbors)
    if (check(*neighbor))
      return result;

  return result;
}

bool isWorldCellSolid(const LevelAsset &asset,
                      const std::vector<const LevelAsset *> &neighbors,
                      int worldCol, int worldRow) {
  const WorldCell cell = findWorldCell(asset, neighbors, worldCol, worldRow);

  // 没被任何房间覆盖的格子是空气，房间边界不在这里建模
  return cell.covered && cell.tile != '0';
}

struct StaticRect {
  Vec2 topLeft;
  Vec2 size;
};

std::vector<StaticRect>
buildStaticShapes(const LevelAsset &asset,
                  const std::vector<const LevelAsset *> &neighbors) {
  std::vector<StaticRect> shapes;

  int left = asset.getX() / 8;
  int top = asset.getY() / 8;
  int right = (asset.getX() + asset.getWidth()) / 8;
  int bottom = (asset.getY() + asset.getHeight()) / 8;

  for (const LevelAsset *neighbor : neighbors) {
    if (neighbor == nullptr)
      continue;

    left = std::min(left, neighbor->getX() / 8);
    top = std::min(top, neighbor->getY() / 8);
    right = std::max(right, (neighbor->getX() + neighbor->getWidth()) / 8);
    bottom = std::max(bottom, (neighbor->getY() + neighbor->getHeight()) / 8);
  }

  for (int row = top; row < bottom; row++) {
    for (int col = left; col < right; col++) {
      if (!isWorldCellSolid(asset, neighbors, col, row))
        continue;

      shapes.push_back(
          {{static_cast<float>(col) * 8.0f, static_cast<float>(row) * 8.0f},
           {8.0f, 8.0f}});
    }
  }

  return shapes;
}

} // namespace

RoomTerrain::RoomTerrain(const LevelAsset &asset) : asset(asset) {}

void RoomTerrain::addNeighbor(const LevelAsset &neighbor) {
  this->neighbors.push_back(&neighbor);
}

void RoomTerrain::activate(scene::Scene &scene) {
  this->body.clearColliders();
  this->body.setMode(BodyMode::Static);
  this->body.getFilter() = CollisionFilter{LayerWorld, 0xFFFFFFFFu};
  this->body.setTransform(Transform2D{});

  for (const StaticRect &rect : buildStaticShapes(this->asset, this->neighbors))
    this->body.addBoxColliderFromTopLeft(rect.size, rect.topLeft);

  this->body.attach(scene.getPhysicsSpace().getWorld2D());
}

void RoomTerrain::deactivate() { this->body.detach(); }

bool RoomTerrain::isSolid(int col, int row) const {
  if (col < 0 || row < 0 || col >= this->asset.getCols() ||
      row >= this->asset.getRows())
    return false;

  return this->asset.getCell(col, row) != '0';
}

bool RoomTerrain::isSolidAt(int worldX, int worldY) const {
  return isWorldCellSolid(
      this->asset, this->neighbors,
      static_cast<int>(std::floor(static_cast<float>(worldX) / 8.0f)),
      static_cast<int>(std::floor(static_cast<float>(worldY) / 8.0f)));
}

SurfaceType RoomTerrain::getSurfaceAt(const math::Vec2 &point) const {
  const WorldCell cell =
      findWorldCell(this->asset, this->neighbors,
                    static_cast<int>(std::floor(point.getX() / 8.0f)),
                    static_cast<int>(std::floor(point.getY() / 8.0f)));

  if (!cell.covered || cell.tile == '0')
    return SurfaceType::None;

  return surfaceFromTile(cell.tile);
}

} // namespace celeste::game
