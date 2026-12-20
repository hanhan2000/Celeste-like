#pragma once

#include "engine/physics/physics_defs.h"

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace celeste::physics {

class SpatialHash2D {
private:
  struct Cell {
    int x = 0;
    int y = 0;

    bool operator==(const Cell &other) const {
      return this->x == other.x && this->y == other.y;
    }
  };

  struct CellHash {
    std::size_t operator()(const Cell &cell) const {
      const std::uint64_t x = static_cast<std::uint32_t>(cell.x) * 73856093u;
      const std::uint64_t y = static_cast<std::uint32_t>(cell.y) * 19349663u;
      return static_cast<std::size_t>(x ^ (y << 1));
    }
  };

  float cellSize = 32.0f;
  std::unordered_map<Cell, std::vector<int>, CellHash> cells;

public:
  explicit SpatialHash2D(float cellSize = 32.0f);

  void clear();
  void insert(int proxy, const AABB2D &bounds);
  void query(const AABB2D &bounds, std::vector<int> &result) const;
};

class SpatialHash3D {
private:
  struct Cell {
    int x = 0;
    int y = 0;
    int z = 0;

    bool operator==(const Cell &other) const {
      return this->x == other.x && this->y == other.y && this->z == other.z;
    }
  };

  struct CellHash {
    std::size_t operator()(const Cell &cell) const {
      const std::uint64_t x = static_cast<std::uint32_t>(cell.x) * 73856093u;
      const std::uint64_t y = static_cast<std::uint32_t>(cell.y) * 19349663u;
      const std::uint64_t z = static_cast<std::uint32_t>(cell.z) * 83492791u;
      return static_cast<std::size_t>(x ^ (y << 1) ^ (z << 2));
    }
  };

  float cellSize = 4.0f;
  std::unordered_map<Cell, std::vector<int>, CellHash> cells;

public:
  explicit SpatialHash3D(float cellSize = 4.0f);

  void clear();
  void insert(int proxy, const AABB3D &bounds);
  void query(const AABB3D &bounds, std::vector<int> &result) const;
};

} // namespace celeste::physics
