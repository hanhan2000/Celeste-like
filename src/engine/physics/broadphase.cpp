#include "engine/physics/broadphase.h"

#include <algorithm>
#include <cmath>

namespace celeste::physics {

SpatialHash2D::SpatialHash2D(float cellSize)
    : cellSize(cellSize > 0.0f ? cellSize : 32.0f) {}

void SpatialHash2D::clear() { this->cells.clear(); }

void SpatialHash2D::insert(int proxy, const AABB2D &bounds) {
  const int minX =
      static_cast<int>(std::floor(bounds.min.getX() / this->cellSize));
  const int maxX =
      static_cast<int>(std::floor(bounds.max.getX() / this->cellSize));
  const int minY =
      static_cast<int>(std::floor(bounds.min.getY() / this->cellSize));
  const int maxY =
      static_cast<int>(std::floor(bounds.max.getY() / this->cellSize));

  for (int y = minY; y <= maxY; y++) {
    for (int x = minX; x <= maxX; x++)
      this->cells[Cell{x, y}].push_back(proxy);
  }
}

void SpatialHash2D::query(const AABB2D &bounds,
                          std::vector<int> &result) const {
  result.clear();

  const int minX =
      static_cast<int>(std::floor(bounds.min.getX() / this->cellSize));
  const int maxX =
      static_cast<int>(std::floor(bounds.max.getX() / this->cellSize));
  const int minY =
      static_cast<int>(std::floor(bounds.min.getY() / this->cellSize));
  const int maxY =
      static_cast<int>(std::floor(bounds.max.getY() / this->cellSize));

  for (int y = minY; y <= maxY; y++) {
    for (int x = minX; x <= maxX; x++) {
      const auto it = this->cells.find(Cell{x, y});
      if (it == this->cells.end())
        continue;

      result.insert(result.end(), it->second.begin(), it->second.end());
    }
  }

  std::sort(result.begin(), result.end());
  result.erase(std::unique(result.begin(), result.end()), result.end());
}

SpatialHash3D::SpatialHash3D(float cellSize)
    : cellSize(cellSize > 0.0f ? cellSize : 4.0f) {}

void SpatialHash3D::clear() { this->cells.clear(); }

void SpatialHash3D::insert(int proxy, const AABB3D &bounds) {
  const int minX = static_cast<int>(std::floor(bounds.min.x / this->cellSize));
  const int maxX = static_cast<int>(std::floor(bounds.max.x / this->cellSize));
  const int minY = static_cast<int>(std::floor(bounds.min.y / this->cellSize));
  const int maxY = static_cast<int>(std::floor(bounds.max.y / this->cellSize));
  const int minZ = static_cast<int>(std::floor(bounds.min.z / this->cellSize));
  const int maxZ = static_cast<int>(std::floor(bounds.max.z / this->cellSize));

  for (int z = minZ; z <= maxZ; z++) {
    for (int y = minY; y <= maxY; y++) {
      for (int x = minX; x <= maxX; x++)
        this->cells[Cell{x, y, z}].push_back(proxy);
    }
  }
}

void SpatialHash3D::query(const AABB3D &bounds,
                          std::vector<int> &result) const {
  result.clear();

  const int minX = static_cast<int>(std::floor(bounds.min.x / this->cellSize));
  const int maxX = static_cast<int>(std::floor(bounds.max.x / this->cellSize));
  const int minY = static_cast<int>(std::floor(bounds.min.y / this->cellSize));
  const int maxY = static_cast<int>(std::floor(bounds.max.y / this->cellSize));
  const int minZ = static_cast<int>(std::floor(bounds.min.z / this->cellSize));
  const int maxZ = static_cast<int>(std::floor(bounds.max.z / this->cellSize));

  for (int z = minZ; z <= maxZ; z++) {
    for (int y = minY; y <= maxY; y++) {
      for (int x = minX; x <= maxX; x++) {
        const auto it = this->cells.find(Cell{x, y, z});
        if (it == this->cells.end())
          continue;

        result.insert(result.end(), it->second.begin(), it->second.end());
      }
    }
  }

  std::sort(result.begin(), result.end());
  result.erase(std::unique(result.begin(), result.end()), result.end());
}

} // namespace celeste::physics
