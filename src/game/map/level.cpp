#include "game/map/level.h"

#include "engine/asset/asset.h"
#include "engine/particle/particle_manager.h"
#include "engine/physics/physics.h"
#include "engine/scenes/scene.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/lamp.h"
#include "game/entity/decorator/wire.h"
#include "game/entity/obstacle/snow_wall.h"
#include "game/entity/player.h"
#include "game/particle/particle_types.h"

#include <cmath>
#include <cstdio>

namespace {

constexpr float CAMERA_OFFSET_X_INTERVAL = 48.0f;
constexpr float CAMERA_OFFSET_Y_INTERVAL = 32.0f;
constexpr int LEGACY_LEVEL_HEIGHT = 184;
constexpr int NORMALIZED_LEVEL_HEIGHT = 180;

void createObstacles(const LevelAsset &asset, Scene &scene,
                     AssetManager &assetManager, ParticleManager &particles,
                     const ParticleTypes &particleTypes,
                     std::vector<Obstacle *> &obstacles) {
  for (const EntityData &entity : asset.getEntities()) {
    if (entity.name != "introCrusher")
      continue;

    if (entity.nodes.empty())
      continue;

    if (entity.width <= 0.0f || entity.height <= 0.0f)
      continue;

    const Vec2 start{static_cast<float>(asset.getX()) + entity.x,
                     static_cast<float>(asset.getY()) + entity.y};
    const Vec2 end{static_cast<float>(asset.getX()) + entity.nodes[0].x,
                   static_cast<float>(asset.getY()) + entity.nodes[0].y};

    auto &obstacle =
        scene.createEntity<SnowWall>(assetManager, particles, particleTypes,
                                     start, end, entity.width, entity.height);

    obstacles.push_back(&obstacle);
  }
}

void createDecorators(const LevelAsset &asset, Scene &scene,
                      const TextureAtlas &textureAtlas,
                      std::vector<Decorator *> &decorators) {
  for (const EntityData &entity : asset.getEntities()) {
    if (entity.name == "lamp") {
      const Vec2 position{static_cast<float>(asset.getX()) + entity.x,
                          static_cast<float>(asset.getY()) + entity.y};

      auto &lamp = scene.createEntity<Lamp>(position, entity.getBool("broken"),
                                            textureAtlas);
      decorators.push_back(&lamp);
      continue;
    }

    if (entity.name != "wire")
      continue;

    if (entity.nodes.empty())
      continue;

    const Vec2 from{static_cast<float>(asset.getX()) + entity.x,
                    static_cast<float>(asset.getY()) + entity.y};
    const Vec2 to{static_cast<float>(asset.getX()) + entity.nodes[0].x,
                  static_cast<float>(asset.getY()) + entity.nodes[0].y};

    auto &wire = scene.createEntity<Wire>(from, to, entity.getBool("above"));
    decorators.push_back(&wire);
  }
}

bool isWorldCellSolid(const LevelAsset &asset,
                      const std::vector<const LevelAsset *> &neighbors,
                      int worldCol, int worldRow) {
  const float cellX = static_cast<float>(worldCol) * 8.0f;
  const float cellY = static_cast<float>(worldRow) * 8.0f;
  bool covered = false;

  auto check = [&](const LevelAsset &source) {
    if (cellX < static_cast<float>(source.getX()) ||
        cellX >= static_cast<float>(source.getX() + source.getWidth()) ||
        cellY < static_cast<float>(source.getY()) ||
        cellY >= static_cast<float>(source.getY() + source.getHeight()))
      return false;

    covered = true;

    const int col =
        static_cast<int>((cellX - static_cast<float>(source.getX())) / 8.0f);
    const int row =
        static_cast<int>((cellY - static_cast<float>(source.getY())) / 8.0f);
    return source.getCell(col, row) != '0';
  };

  if (check(asset))
    return true;

  for (const LevelAsset *neighbor : neighbors)
    if (check(*neighbor))
      return true;

  return !covered;
}

} // namespace

Level::Level(const LevelAsset &asset, Scene &scene, AssetManager &assetManager,
             TextureAtlas &textureAtlas, ParticleManager &particles,
             const ParticleTypes &particleTypes)
    : asset(asset) {
  createObstacles(this->asset, scene, assetManager, particles, particleTypes,
                  this->obstacles);
  createDecorators(this->asset, scene, textureAtlas, this->decorators);

  if (!this->levelPainter.load(assetManager, this->asset, textureAtlas))
    std::fprintf(stderr, "LevelPainter 加载失败\n");
}

void Level::activate(Physics2D &physics) {
  if (this->active)
    return;

  for (auto &obstacle : this->obstacles)
    physics.addBody(obstacle->getBody());

  this->active = true;
}

void Level::deactivate(Physics2D &physics) {
  if (!this->active)
    return;

  for (auto &obstacle : this->obstacles)
    physics.removeBody(obstacle->getBody());

  this->active = false;
}

void Level::addTerrainNeighbor(const LevelAsset &neighbor) {
  this->terrainNeighbors.push_back(&neighbor);
}

bool Level::isSolid(int col, int row) const {
  if (col < 0 || row < 0 || col >= this->asset.getCols() ||
      row >= this->asset.getRows())
    return true;

  return this->asset.getCell(col, row) != '0';
}

bool Level::isSolidAt(int worldX, int worldY) const {
  return isWorldCellSolid(
      this->asset, this->terrainNeighbors,
      static_cast<int>(std::floor(static_cast<float>(worldX) / 8.0f)),
      static_cast<int>(std::floor(static_cast<float>(worldY) / 8.0f)));
}

bool Level::isSolidRect(float x, float y, float width, float height) const {
  const int left = static_cast<int>(std::floor(x / 8.0f));
  const int right = static_cast<int>(std::floor((x + width - 1.0f) / 8.0f));

  const int top = static_cast<int>(std::floor(y / 8.0f));
  const int bottom = static_cast<int>(std::floor((y + height - 1.0f) / 8.0f));

  for (int row = top; row <= bottom; row++) {
    for (int col = left; col <= right; col++) {
      if (!isWorldCellSolid(this->asset, this->terrainNeighbors, col, row))
        continue;

      return true;
    }
  }

  return false;
}

void Level::update(float dt, Player &player) {
  if (!this->active)
    return;

  for (auto &obstacle : this->obstacles) {
    obstacle->checkTrigger(player);
    obstacle->update(dt);
  }

  for (auto &decorator : this->decorators)
    decorator->update(dt);

  this->levelPainter.update(dt);
}

void Level::render(Paint &paint) {
  this->levelPainter.draw(paint);

  for (auto &decorator : this->decorators)
    decorator->draw(paint);

  for (auto &obstacle : this->obstacles)
    obstacle->draw(paint);
}

void Level::present(float alpha) {
  for (auto &obstacle : this->obstacles)
    obstacle->present(alpha);

  for (auto &decorator : this->decorators)
    decorator->present(alpha);
}

const LevelAsset &Level::getAsset() const { return this->asset; }

Vec2 Level::getCameraOffset() const {
  return {this->asset.getCameraOffsetX() * CAMERA_OFFSET_X_INTERVAL,
          this->asset.getCameraOffsetY() * CAMERA_OFFSET_Y_INTERVAL};
}

float Level::getCameraBoundsHeight() const {
  const int height = this->asset.getHeight();
  if (height == LEGACY_LEVEL_HEIGHT)
    return static_cast<float>(NORMALIZED_LEVEL_HEIGHT);
  return static_cast<float>(height);
}
