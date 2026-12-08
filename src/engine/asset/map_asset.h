#pragma once

#include "asset.h"

#include <string>
#include <vector>

struct Level {
  std::string name;

  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;

  int cols = 0;
  int rows = 0;

  std::vector<char> cells;

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;
};

class MapAsset : public Asset {
private:
  std::string package;

  std::vector<Level> levels;

public:
  static constexpr const char *TYPE_NAME = "map";

  bool load(const std::string &path) override;

  const std::vector<Level> &getLevels() const { return this->levels; }
};
