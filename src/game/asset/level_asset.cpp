#include "game/asset/level_asset.h"

#include <cstddef>
#include <utility>

namespace celeste::game {

bool EntityData::getBool(const std::string &key, bool fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  const auto *value = std::get_if<bool>(&it->second);
  return value != nullptr ? *value : fallback;
}

int EntityData::getInt(const std::string &key, int fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<int>(&it->second))
    return *value;
  if (const auto *value = std::get_if<float>(&it->second))
    return static_cast<int>(*value);

  return fallback;
}

float EntityData::getFloat(const std::string &key, float fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<float>(&it->second))
    return *value;
  if (const auto *value = std::get_if<int>(&it->second))
    return static_cast<float>(*value);

  return fallback;
}

std::string EntityData::getString(const std::string &key,
                                  const std::string &fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  const auto *value = std::get_if<std::string>(&it->second);
  return value != nullptr ? *value : fallback;
}

std::string LevelAsset::getName() const { return this->name; }

void LevelAsset::setName(std::string name) { this->name = std::move(name); }

int LevelAsset::getX() const { return this->x; }

void LevelAsset::setX(int x) {
  const float delta = static_cast<float>(x - this->x);
  this->x = x;

  for (math::Vec2 &spawn : this->spawns)
    spawn.setX(spawn.getX() + delta);
}

int LevelAsset::getY() const { return this->y; }

void LevelAsset::setY(int y) {
  const float delta = static_cast<float>(y - this->y);
  this->y = y;

  for (math::Vec2 &spawn : this->spawns)
    spawn.setY(spawn.getY() + delta);
}

int LevelAsset::getWidth() const { return this->width; }

void LevelAsset::setWidth(int width) { this->width = width; }

int LevelAsset::getHeight() const { return this->height; }

void LevelAsset::setHeight(int height) { this->height = height; }

float LevelAsset::getCameraOffsetX() const { return this->cameraOffsetX; }

void LevelAsset::setCameraOffsetX(float cameraOffsetX) {
  this->cameraOffsetX = cameraOffsetX;
}

float LevelAsset::getCameraOffsetY() const { return this->cameraOffsetY; }

void LevelAsset::setCameraOffsetY(float cameraOffsetY) {
  this->cameraOffsetY = cameraOffsetY;
}

bool LevelAsset::isDark() const { return this->dark; }

void LevelAsset::setDark(bool dark) { this->dark = dark; }

int LevelAsset::getCols() const { return this->cols; }

void LevelAsset::setCols(int cols) { this->cols = cols; }

int LevelAsset::getRows() const { return this->rows; }

void LevelAsset::setRows(int rows) { this->rows = rows; }

void LevelAsset::resizeCells(int cols, int rows) {
  this->cols = cols;
  this->rows = rows;

  this->cells.assign(static_cast<std::size_t>(cols * rows), '0');
}

void LevelAsset::resizeBackgroundCells(int cols, int rows) {
  this->cols = cols;
  this->rows = rows;

  this->backgroundCells.assign(static_cast<std::size_t>(cols * rows), '0');
}

void LevelAsset::setCell(int col, int row, char value) {
  if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
    return;

  this->cells[static_cast<std::size_t>(row) * this->cols + col] = value;
}

void LevelAsset::setBackgroundCell(int col, int row, char value) {
  if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
    return;

  this->backgroundCells[static_cast<std::size_t>(row) * this->cols + col] =
      value;
}

char LevelAsset::getCell(int col, int row) const {
  if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
    return '0';

  return this->cells[static_cast<std::size_t>(row) * this->cols + col];
}

const std::vector<char> &LevelAsset::getSolidCells() const {
  return this->cells;
}

const std::vector<char> &LevelAsset::getBackgroundCells() const {
  return this->backgroundCells;
}

const SceneryLayerData &LevelAsset::getBackgroundScenery() const {
  return this->backgroundScenery;
}

void LevelAsset::setBackgroundScenery(SceneryLayerData scenery) {
  this->backgroundScenery = std::move(scenery);
}

const SceneryLayerData &LevelAsset::getForegroundScenery() const {
  return this->foregroundScenery;
}

void LevelAsset::setForegroundScenery(SceneryLayerData scenery) {
  this->foregroundScenery = std::move(scenery);
}

const std::vector<DecalData> &LevelAsset::getBackgroundDecals() const {
  return this->backgroundDecals;
}

void LevelAsset::setBackgroundDecals(std::vector<DecalData> decals) {
  this->backgroundDecals = std::move(decals);
}

const std::vector<DecalData> &LevelAsset::getForegroundDecals() const {
  return this->foregroundDecals;
}

void LevelAsset::setForegroundDecals(std::vector<DecalData> decals) {
  this->foregroundDecals = std::move(decals);
}

const std::vector<EntityData> &LevelAsset::getEntities() const {
  return this->entities;
}

void LevelAsset::setEntities(std::vector<EntityData> entities) {
  this->entities = std::move(entities);
  this->spawns.clear();

  for (const EntityData &entity : this->entities) {
    if (entity.name != "player")
      continue;

    this->spawns.push_back(
        {static_cast<float>(this->x) + entity.x,
         static_cast<float>(this->y) + entity.y});
  }
}

const std::vector<math::Vec2> &LevelAsset::getSpawns() const {
  return this->spawns;
}

const std::string &LevelAsset::getMusic() const { return this->music; }

void LevelAsset::setMusic(std::string music) { this->music = std::move(music); }

const std::string &LevelAsset::getAltMusic() const { return this->altMusic; }

void LevelAsset::setAltMusic(std::string altMusic) {
  this->altMusic = std::move(altMusic);
}

const std::string &LevelAsset::getAmbience() const { return this->ambience; }

void LevelAsset::setAmbience(std::string ambience) {
  this->ambience = std::move(ambience);
}

bool LevelAsset::isMusicLayerEnabled(int layer) const {
  if (layer < 0 || layer >= static_cast<int>(this->musicLayers.size()))
    return false;

  return this->musicLayers[static_cast<std::size_t>(layer)];
}

void LevelAsset::setMusicLayers(std::array<bool, 4> layers) {
  this->musicLayers = layers;
}

bool LevelAsset::shouldDelayAltMusicFade() const {
  return this->delayAltMusicFade;
}

void LevelAsset::setDelayAltMusicFade(bool delay) {
  this->delayAltMusicFade = delay;
}

const std::vector<TriggerData> &LevelAsset::getTriggers() const {
  return this->triggers;
}

void LevelAsset::setTriggers(std::vector<TriggerData> triggers) {
  this->triggers = std::move(triggers);
}

} // namespace celeste::game
