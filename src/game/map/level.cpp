#include "game/map/level.h"

#include "engine/asset/asset.h"
#include "engine/physics/physics.h"
#include "engine/scenes/scene.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/lamp.h"
#include "game/entity/decorator/wire.h"
#include "game/entity/obstacle/snow_wall.h"
#include "game/entity/player.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr float CAMERA_OFFSET_X_INTERVAL = 48.0f;
constexpr float CAMERA_OFFSET_Y_INTERVAL = 32.0f;
constexpr int LEGACY_LEVEL_HEIGHT = 184;
constexpr int NORMALIZED_LEVEL_HEIGHT = 180;

void createObstacles(const LevelAsset &asset, Scene &scene,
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
        scene.createEntity<SnowWall>(start, end, entity.width, entity.height);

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

std::vector<RectShape2D> buildStaticShapes(
    const LevelAsset &asset,
    const std::vector<const LevelAsset *> &neighbors) {
  std::vector<RectShape2D> shapes;

  int left = asset.getX() / 8;
  int top = asset.getY() / 8;
  int right = (asset.getX() + asset.getWidth()) / 8;
  int bottom = (asset.getY() + asset.getHeight()) / 8;

  for (const LevelAsset *neighbor : neighbors) {
    if (neighbor == nullptr)
      continue;

    left = std::min(left, neighbor->getX() / 8);
    top = std::min(top, neighbor->getY() / 8);
    right = std::max(right, (neighbor->getX() + neighbor->getWidth()) / 8);
    bottom =
        std::max(bottom, (neighbor->getY() + neighbor->getHeight()) / 8);
  }

  // 当前规则：关卡覆盖区域之外视为实心，生成外圈一格碰撞。
  left -= 1;
  top -= 1;
  right += 1;
  bottom += 1;

  for (int row = top; row < bottom; row++) {
    for (int col = left; col < right; col++) {
      if (!isWorldCellSolid(asset, neighbors, col, row))
        continue;

      shapes.push_back({{static_cast<float>(col) * 8.0f,
                         static_cast<float>(row) * 8.0f},
                        {8.0f, 8.0f}});
    }
  }

  return shapes;
}

} // namespace

Level::Level(const LevelAsset &asset, Scene &scene)
    : asset(asset), scene(scene) {
  AssetManager *assets = scene.getService<AssetManager>();
  TextureAtlas *atlas = scene.getService<TextureAtlas>();
  if (assets == nullptr || atlas == nullptr)
    return;

  createObstacles(this->asset, scene, this->obstacles);
  createDecorators(this->asset, scene, *atlas, this->decorators);

  if (!this->levelPainter.load(*assets, this->asset, *atlas))
    std::fprintf(stderr, "LevelPainter 加载失败\n");
}

void Level::activate() {
  if (this->active)
    return;

  Physics2D *physics = this->scene.getService<Physics2D>();
  if (physics == nullptr)
    return;

  this->staticBody = physics->createStaticBody(
      buildStaticShapes(this->asset, this->terrainNeighbors));

  for (auto &obstacle : this->obstacles)
    physics->addBody(obstacle->getBody());

  this->active = true;
}

void Level::deactivate() {
  if (!this->active)
    return;

  Physics2D *physics = this->scene.getService<Physics2D>();
  if (physics == nullptr)
    return;

  physics->destroyStaticBody(this->staticBody);
  this->staticBody = 0;

  for (auto &obstacle : this->obstacles)
    physics->removeBody(obstacle->getBody());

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
