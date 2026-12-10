#pragma once

#include "asset.h"
#include "engine/physics/terrian.h"

#include <string>
#include <vector>

class Level : public Terrian2D {
private:
  std::string name;

  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;

  int cols = 0;
  int rows = 0;

  std::vector<char> cells;

public:
  std::string getName() const { return this->name; }
  void setName(std::string name) { this->name = name; }

  int getX() const { return this->x; }
  void setX(int x) { this->x = x; }

  int getY() const { return this->y; }
  void setY(int y) { this->y = y; }

  int getWidth() const { return this->width; }
  void setWidth(int width) { this->width = width; }

  int getHeight() const { return this->height; }
  void setHeight(int height) { this->height = height; }

  int getCols() const { return this->cols; }
  void setCols(int cols) { this->cols = cols; }

  int getRows() const { return this->rows; }
  void setRows(int rows) { this->rows = rows; }

  std::vector<char> &getCells() { return this->cells; }
  const std::vector<char> &getCells() const { return this->cells; }

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  bool isSolidRect(float x, float y, float width, float height) const override;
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
