#pragma once

#include "engine/math/vec.h"
#include "engine/physics/body2d.h"
#include "game/map/surface.h"

#include <vector>

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class LevelAsset;

// 房间及其相邻房间的静态地形：格子查询与碰撞体构建。
class RoomTerrain {
private:
  const LevelAsset &asset;
  std::vector<const LevelAsset *> neighbors;
  physics::Body2D body;

public:
  explicit RoomTerrain(const LevelAsset &asset);

  void addNeighbor(const LevelAsset &neighbor);
  void activate(scene::Scene &scene);
  void deactivate();

  bool isSolid(int col, int row) const;
  bool isSolidAt(int worldX, int worldY) const;
  SurfaceType getSurfaceAt(const math::Vec2 &point) const;
};

} // namespace celeste::game
