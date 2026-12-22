#include "game/map/map_layout.h"

#include "game/asset/level_asset.h"
#include "game/asset/map_asset.h"

namespace celeste::game {

using namespace celeste::math;

namespace {

constexpr float TRANSITION_TRIGGER_DEPTH = 2.0f;

bool areAdjacent(const LevelAsset &a, const LevelAsset &b) {
  const int aRight = a.getX() + a.getWidth();
  const int aBottom = a.getY() + a.getHeight();
  const int bRight = b.getX() + b.getWidth();
  const int bBottom = b.getY() + b.getHeight();

  const bool overlapsX = a.getX() < bRight && b.getX() < aRight;
  const bool overlapsY = a.getY() < bBottom && b.getY() < aBottom;

  const bool sideBySide =
      (aRight == b.getX() || bRight == a.getX()) && overlapsY;
  const bool stacked =
      (aBottom == b.getY() || bBottom == a.getY()) && overlapsX;

  return sideBySide || stacked;
}

bool isInsideTarget(const LevelAsset &target, MapLayout::Side side,
                    const Vec2 &center) {
  const float left = static_cast<float>(target.getX());
  const float top = static_cast<float>(target.getY());
  const float right = left + static_cast<float>(target.getWidth());
  const float bottom = top + static_cast<float>(target.getHeight());

  if (center.getX() < left || center.getX() > right || center.getY() < top ||
      center.getY() > bottom)
    return false;

  if (side == MapLayout::Side::Left)
    return center.getX() <= right - TRANSITION_TRIGGER_DEPTH;
  if (side == MapLayout::Side::Right)
    return center.getX() >= left + TRANSITION_TRIGGER_DEPTH;
  if (side == MapLayout::Side::Up)
    return center.getY() <= bottom - TRANSITION_TRIGGER_DEPTH;

  return center.getY() >= top + TRANSITION_TRIGGER_DEPTH;
}

} // namespace

MapLayout::MapLayout(const MapAsset &asset) : asset(asset) {}

std::vector<const LevelAsset *>
MapLayout::getNeighbors(const LevelAsset &level) const {
  std::vector<const LevelAsset *> neighbors;

  for (const LevelAsset &candidate : this->asset.getLevels()) {
    if (&candidate == &level)
      continue;
    if (!areAdjacent(level, candidate))
      continue;

    neighbors.push_back(&candidate);
  }

  return neighbors;
}

const LevelAsset *MapLayout::findNeighbor(const LevelAsset &from, Side side,
                                          const Vec2 &center) const {
  const int fromLeft = from.getX();
  const int fromTop = from.getY();
  const int fromRight = fromLeft + from.getWidth();
  const int fromBottom = fromTop + from.getHeight();

  for (const LevelAsset &candidate : this->asset.getLevels()) {
    if (&candidate == &from)
      continue;
    if (!areAdjacent(from, candidate))
      continue;

    const int left = candidate.getX();
    const int top = candidate.getY();
    const int right = left + candidate.getWidth();
    const int bottom = top + candidate.getHeight();

    const bool coversY = center.getY() > static_cast<float>(top) &&
                         center.getY() < static_cast<float>(bottom);
    const bool coversX = center.getX() > static_cast<float>(left) &&
                         center.getX() < static_cast<float>(right);

    if (side == Side::Left && right == fromLeft && coversY)
      return &candidate;

    if (side == Side::Right && left == fromRight && coversY)
      return &candidate;

    if (side == Side::Up && bottom == fromTop && coversX)
      return &candidate;

    if (side == Side::Down && top == fromBottom && coversX)
      return &candidate;
  }

  return nullptr;
}

const LevelAsset *MapLayout::findExitTarget(const LevelAsset &from,
                                            const Vec2 &center,
                                            Vec2 &direction) const {
  const Side sides[] = {Side::Left, Side::Right, Side::Up, Side::Down};

  for (Side side : sides) {
    const LevelAsset *candidate = this->findNeighbor(from, side, center);
    if (candidate == nullptr)
      continue;
    if (!isInsideTarget(*candidate, side, center))
      continue;

    if (side == Side::Left)
      direction = {-1.0f, 0.0f};
    else if (side == Side::Right)
      direction = {1.0f, 0.0f};
    else if (side == Side::Up)
      direction = {0.0f, -1.0f};
    else
      direction = {0.0f, 1.0f};

    return candidate;
  }

  return nullptr;
}

} // namespace celeste::game
