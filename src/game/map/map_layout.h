#pragma once

#include "engine/math/vec.h"

#include <vector>

namespace celeste::game {

class LevelAsset;
class MapAsset;

// 地图内房间的静态布局关系，不依赖场景和实体
class MapLayout {
public:
  enum class Side { Left, Right, Up, Down };

private:
  const MapAsset &asset;

public:
  explicit MapLayout(const MapAsset &asset);

  std::vector<const LevelAsset *> getNeighbors(const LevelAsset &level) const;

  const LevelAsset *findNeighbor(const LevelAsset &from, Side side,
                                 const math::Vec2 &center) const;

  const LevelAsset *findExitTarget(const LevelAsset &from,
                                   const math::Vec2 &center,
                                   math::Vec2 &direction) const;
};

} // namespace celeste::game
