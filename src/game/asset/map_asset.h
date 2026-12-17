#pragma once

#include "engine/asset/asset.h"
#include "engine/physics/terrian.h"

#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

struct SceneryLayerData {
  int cols = 0;
  int rows = 0;
  std::vector<int> tiles;
};

struct DecalData {
  float x = 0.0f;
  float y = 0.0f;
  float scaleX = 1.0f;
  float scaleY = 1.0f;
  std::string texture;
};

struct EntityNodeData {
  float x = 0.0f;
  float y = 0.0f;
};

struct EntityData {
  using AttributeValue = std::variant<bool, int, float, std::string>;

  std::string name;

  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;

  std::vector<EntityNodeData> nodes;

  std::unordered_map<std::string, AttributeValue> attributes;

  bool getBool(const std::string &key, bool fallback = false) const;
  int getInt(const std::string &key, int fallback = 0) const;
  float getFloat(const std::string &key, float fallback = 0.0f) const;
  std::string getString(const std::string &key,
                        const std::string &fallback = "") const;
};

struct StyleLayerData {
  std::string texture;

  float x = 0.0f;
  float y = 0.0f;
  float scrollX = 0.0f;
  float scrollY = 0.0f;
  float alpha = 1.0f;

  bool loopX = false;
  bool loopY = false;
};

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
  std::vector<char> backgroundCells;

  SceneryLayerData backgroundScenery;
  SceneryLayerData foregroundScenery;

  std::vector<DecalData> backgroundDecals;
  std::vector<DecalData> foregroundDecals;

  std::vector<EntityData> entities;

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

  void resizeCells(int cols, int rows) {
    this->cols = cols;
    this->rows = rows;

    this->cells.assign(static_cast<size_t>(cols * rows), '0');
  }

  void resizeBackgroundCells(int cols, int rows) {
    this->cols = cols;
    this->rows = rows;

    this->backgroundCells.assign(static_cast<size_t>(cols * rows), '0');
  }

  void setCell(int col, int row, char value) {
    if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
      return;

    this->cells[static_cast<size_t>(row) * this->cols + col] = value;
  }

  void setBackgroundCell(int col, int row, char value) {
    if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
      return;

    this->backgroundCells[static_cast<size_t>(row) * this->cols + col] = value;
  }

  char getCell(int col, int row) const {
    if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
      return '0';

    return this->cells[static_cast<size_t>(row) * this->cols + col];
  }

  const std::vector<char> &getSolidCells() const { return this->cells; }
  const std::vector<char> &getBackgroundCells() const {
    return this->backgroundCells;
  }

  const SceneryLayerData &getBackgroundScenery() const {
    return this->backgroundScenery;
  }
  void setBackgroundScenery(SceneryLayerData scenery) {
    this->backgroundScenery = std::move(scenery);
  }

  const SceneryLayerData &getForegroundScenery() const {
    return this->foregroundScenery;
  }
  void setForegroundScenery(SceneryLayerData scenery) {
    this->foregroundScenery = std::move(scenery);
  }

  const std::vector<DecalData> &getBackgroundDecals() const {
    return this->backgroundDecals;
  }
  void setBackgroundDecals(std::vector<DecalData> decals) {
    this->backgroundDecals = std::move(decals);
  }

  const std::vector<DecalData> &getForegroundDecals() const {
    return this->foregroundDecals;
  }
  void setForegroundDecals(std::vector<DecalData> decals) {
    this->foregroundDecals = std::move(decals);
  }

  const std::vector<EntityData> &getEntities() const { return this->entities; }
  void setEntities(std::vector<EntityData> entities) {
    this->entities = std::move(entities);
  }

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  bool isSolidRect(float x, float y, float width, float height) const override;
};

class MapAsset : public Asset {
private:
  std::string package;

  std::vector<Level> levels;

  std::vector<StyleLayerData> styleBackgrounds;
  std::vector<StyleLayerData> styleForegrounds;

public:
  static constexpr const char *TYPE_NAME = "map";

  bool load(AssetManager &assetManager, const std::string &path) override;

  const std::vector<Level> &getLevels() const { return this->levels; }

  const std::vector<StyleLayerData> &getStyleBackgrounds() const {
    return this->styleBackgrounds;
  }

  const std::vector<StyleLayerData> &getStyleForegrounds() const {
    return this->styleForegrounds;
  }
};
