#pragma once

#include "engine/math/vec.h"

#include <array>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace celeste::game {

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

using TriggerData = EntityData;

class LevelAsset {
private:
  std::string name;

  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;

  float cameraOffsetX = 0.0f;
  float cameraOffsetY = 0.0f;
  bool dark = false;

  int cols = 0;
  int rows = 0;

  std::vector<char> cells;
  std::vector<char> backgroundCells;

  SceneryLayerData backgroundScenery;
  SceneryLayerData foregroundScenery;

  std::vector<DecalData> backgroundDecals;
  std::vector<DecalData> foregroundDecals;

  std::vector<EntityData> entities;
  std::vector<math::Vec2> spawns;

  std::string music;
  std::string altMusic;
  std::string ambience;
  std::array<bool, 4> musicLayers{};
  bool delayAltMusicFade = false;

  std::vector<TriggerData> triggers;

public:
  std::string getName() const;
  void setName(std::string name);

  int getX() const;
  void setX(int x);

  int getY() const;
  void setY(int y);

  int getWidth() const;
  void setWidth(int width);

  int getHeight() const;
  void setHeight(int height);

  float getCameraOffsetX() const;
  void setCameraOffsetX(float cameraOffsetX);

  float getCameraOffsetY() const;
  void setCameraOffsetY(float cameraOffsetY);

  bool isDark() const;
  void setDark(bool dark);

  int getCols() const;
  void setCols(int cols);

  int getRows() const;
  void setRows(int rows);

  void resizeCells(int cols, int rows);
  void resizeBackgroundCells(int cols, int rows);

  void setCell(int col, int row, char value);
  void setBackgroundCell(int col, int row, char value);

  char getCell(int col, int row) const;

  const std::vector<char> &getSolidCells() const;
  const std::vector<char> &getBackgroundCells() const;

  const SceneryLayerData &getBackgroundScenery() const;
  void setBackgroundScenery(SceneryLayerData scenery);

  const SceneryLayerData &getForegroundScenery() const;
  void setForegroundScenery(SceneryLayerData scenery);

  const std::vector<DecalData> &getBackgroundDecals() const;
  void setBackgroundDecals(std::vector<DecalData> decals);

  const std::vector<DecalData> &getForegroundDecals() const;
  void setForegroundDecals(std::vector<DecalData> decals);

  const std::vector<EntityData> &getEntities() const;
  void setEntities(std::vector<EntityData> entities);

  const std::string &getMusic() const;
  void setMusic(std::string music);

  const std::string &getAltMusic() const;
  void setAltMusic(std::string altMusic);

  const std::string &getAmbience() const;
  void setAmbience(std::string ambience);

  bool isMusicLayerEnabled(int layer) const;
  void setMusicLayers(std::array<bool, 4> layers);

  bool shouldDelayAltMusicFade() const;
  void setDelayAltMusicFade(bool delay);

  const std::vector<TriggerData> &getTriggers() const;
  void setTriggers(std::vector<TriggerData> triggers);

  const std::vector<math::Vec2> &getSpawns() const;
};

} // namespace celeste::game
