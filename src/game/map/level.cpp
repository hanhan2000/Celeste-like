#include "game/map/level.h"

#include "engine/asset/asset_scope.h"
#include "engine/physics/world2d.h"
#include "engine/render/canvas_item.h"
#include "engine/scene/scene.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/flutter_bird.h"
#include "game/entity/decorator/lamp.h"
#include "game/entity/decorator/wire.h"
#include "game/entity/npc00_granny.h"
#include "game/entity/obstacle/snow_wall.h"
#include "game/entity/player.h"
#include "game/entity/vehicle/car.h"
#include "game/physics_layers.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::scene;

namespace {

constexpr float CAMERA_OFFSET_X_INTERVAL = 48.0f;
constexpr float CAMERA_OFFSET_Y_INTERVAL = 32.0f;
constexpr int LEGACY_LEVEL_HEIGHT = 184;
constexpr int NORMALIZED_LEVEL_HEIGHT = 180;
constexpr float FALL_DEATH_MARGIN = 4.0f;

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
                      std::vector<Decorator *> &decorators, Level &level) {
  for (const EntityData &entity : asset.getEntities()) {
    if (entity.name == "flutterbird") {
      const Vec2 position{static_cast<float>(asset.getX()) + entity.x,
                          static_cast<float>(asset.getY()) + entity.y};

      auto &bird = scene.createEntity<FlutterBird>(position, level);
      decorators.push_back(&bird);
      continue;
    }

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

void createCars(const LevelAsset &asset, Scene &scene, std::vector<Car *> &cars,
                Level &level) {
  for (const EntityData &entity : asset.getEntities()) {
    if (entity.name != "introCar")
      continue;

    const Vec2 position{static_cast<float>(asset.getX()) + entity.x,
                        static_cast<float>(asset.getY()) + entity.y};

    auto &car = scene.createEntity<Car>(position, level);
    cars.push_back(&car);
  }
}

struct WorldCell {
  bool covered = false;
  char tile = '0';
};

WorldCell findWorldCell(const LevelAsset &asset,
                        const std::vector<const LevelAsset *> &neighbors,
                        int worldCol, int worldRow) {
  const float cellX = static_cast<float>(worldCol) * 8.0f;
  const float cellY = static_cast<float>(worldRow) * 8.0f;
  WorldCell result;

  auto check = [&](const LevelAsset &source) {
    if (cellX < static_cast<float>(source.getX()) ||
        cellX >= static_cast<float>(source.getX() + source.getWidth()) ||
        cellY < static_cast<float>(source.getY()) ||
        cellY >= static_cast<float>(source.getY() + source.getHeight()))
      return false;

    result.covered = true;

    const int col =
        static_cast<int>((cellX - static_cast<float>(source.getX())) / 8.0f);
    const int row =
        static_cast<int>((cellY - static_cast<float>(source.getY())) / 8.0f);
    const char tile = source.getCell(col, row);
    if (tile == '0')
      return false;

    result.tile = tile;
    return true;
  };

  if (check(asset))
    return result;

  for (const LevelAsset *neighbor : neighbors)
    if (check(*neighbor))
      return result;

  return result;
}

bool isWorldCellSolid(const LevelAsset &asset,
                      const std::vector<const LevelAsset *> &neighbors,
                      int worldCol, int worldRow) {
  const WorldCell cell = findWorldCell(asset, neighbors, worldCol, worldRow);
  if (!cell.covered)
    return true;

  return cell.tile != '0';
}

struct StaticRect {
  Vec2 topLeft;
  Vec2 size;
};

std::vector<StaticRect>
buildStaticShapes(const LevelAsset &asset,
                  const std::vector<const LevelAsset *> &neighbors) {
  std::vector<StaticRect> shapes;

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
    bottom = std::max(bottom, (neighbor->getY() + neighbor->getHeight()) / 8);
  }

  // 关卡覆盖区域之外视为实心；左、上、右生成外圈碰撞，
  // 底部留空，作为掉出房间的死亡区。
  left -= 1;
  top -= 1;
  right += 1;

  for (int row = top; row < bottom; row++) {
    for (int col = left; col < right; col++) {
      if (!isWorldCellSolid(asset, neighbors, col, row))
        continue;

      shapes.push_back(
          {{static_cast<float>(col) * 8.0f, static_cast<float>(row) * 8.0f},
           {8.0f, 8.0f}});
    }
  }

  return shapes;
}

} // namespace

void Level::applyClipRect(render::CanvasItem &item) {
  item.setClipRect(static_cast<float>(this->asset.getX()),
                   static_cast<float>(this->asset.getY()),
                   static_cast<float>(this->asset.getWidth()),
                   static_cast<float>(this->asset.getHeight()));
}

Level::Level(const LevelAsset &asset, Scene &scene, Player &player)
    : asset(asset), scene(scene) {
  this->updateRespawnPoint(
      {static_cast<float>(this->asset.getX()),
       static_cast<float>(this->asset.getY() + this->asset.getHeight())});

  TextureAtlas *atlas =
      scene.getAssets().load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return;

  createObstacles(this->asset, scene, this->obstacles);
  createDecorators(this->asset, scene, *atlas, this->decorators, *this);
  createCars(this->asset, scene, this->cars, *this);

  for (const EntityData &entity : this->asset.getEntities()) {
    if (entity.name != "npc")
      continue;
    if (entity.getString("npc") != "granny_00_house")
      continue;

    const Vec2 position{static_cast<float>(asset.getX()) + entity.x,
                        static_cast<float>(asset.getY()) + entity.y};
    auto &npc = scene.createEntity<NPC00Granny>(*this, player, position);
    this->npcs.push_back(&npc);
  }

  if (!this->levelPainter.load(scene.getAssets(), this->asset, *atlas))
    std::fprintf(stderr, "LevelPainter 加载失败\n");

  this->levelPainter.attach(scene.getRenderSpace());

  this->applyClipRect(this->levelPainter);

  for (Decorator *decorator : this->decorators)
    this->applyClipRect(*decorator);

  for (Car *car : this->cars)
    this->applyClipRect(*car);

  for (Obstacle *obstacle : this->obstacles)
    this->applyClipRect(*obstacle);

  for (NPC00Granny *npc : this->npcs)
    this->applyClipRect(*npc);
}

void Level::activate() {
  if (this->active)
    return;

  PhysicsWorld2D &world = this->scene.getPhysicsSpace().getWorld2D();

  this->terrainBody.clearColliders();
  this->terrainBody.setMode(BodyMode::Static);
  this->terrainBody.getFilter() = CollisionFilter{LayerWorld, 0xFFFFFFFFu};
  this->terrainBody.setTransform(Transform2D{});
  for (const StaticRect &rect :
       buildStaticShapes(this->asset, this->terrainNeighbors))
    this->terrainBody.addBoxColliderFromTopLeft(rect.size, rect.topLeft);
  this->terrainBody.attach(world);

  for (auto &obstacle : this->obstacles)
    obstacle->getBody()->attach(world);

  for (Car *car : this->cars)
    car->activate(world);

  this->active = true;
}

void Level::deactivate() {
  if (!this->active)
    return;

  this->terrainBody.detach();

  for (auto &obstacle : this->obstacles)
    obstacle->getBody()->detach();

  for (Car *car : this->cars)
    car->deactivate();

  this->active = false;
}

void Level::addTerrainNeighbor(const LevelAsset &neighbor) {
  this->terrainNeighbors.push_back(&neighbor);
}

void Level::addDecorator(Decorator &decorator) {
  this->decorators.push_back(&decorator);
  this->applyClipRect(decorator);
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

SurfaceType Level::getSurfaceAt(const Vec2 &point) const {
  const WorldCell cell =
      findWorldCell(this->asset, this->terrainNeighbors,
                    static_cast<int>(std::floor(point.getX() / 8.0f)),
                    static_cast<int>(std::floor(point.getY() / 8.0f)));

  if (!cell.covered || cell.tile == '0')
    return SurfaceType::None;

  return surfaceFromTile(cell.tile);
}

SurfaceType Level::getStepSurface(const Vec2 &foot, float halfWidth) const {
  constexpr float STEP_PROBE_DEPTH = 4.0f;
  const float y = foot.getY() + STEP_PROBE_DEPTH;

  SurfaceType surface = this->getSurfaceAt({foot.getX(), y});
  if (surface != SurfaceType::None)
    return surface;

  surface = this->getSurfaceAt({foot.getX() - halfWidth, y});
  if (surface != SurfaceType::None)
    return surface;

  return this->getSurfaceAt({foot.getX() + halfWidth, y});
}

void Level::update(float dt, Player &player) {
  if (!this->active)
    return;

  for (Car *car : this->cars)
    car->update(dt);

  if (!player.isDead() && player.getBody()->getBounds().min.getY() >
                              this->getBottom() + FALL_DEATH_MARGIN) {
    player.die();
    return;
  }

  for (auto &obstacle : this->obstacles) {
    obstacle->checkTrigger(player);
    obstacle->update(dt);
  }

  for (auto &decorator : this->decorators)
    decorator->update(dt);

  for (NPC00Granny *npc : this->npcs)
    npc->update(dt);

  this->levelPainter.update(dt);
}

void Level::present(float alpha) {
  for (auto &obstacle : this->obstacles)
    obstacle->present(alpha);

  for (auto &decorator : this->decorators)
    decorator->present(alpha);
}

void Level::setVisible(bool visible) {
  this->levelPainter.setVisible(visible);

  for (Decorator *decorator : this->decorators)
    decorator->setVisible(visible);

  for (Car *car : this->cars)
    car->setVisible(visible);

  for (Obstacle *obstacle : this->obstacles)
    obstacle->setVisible(visible);

  for (NPC00Granny *npc : this->npcs)
    npc->setVisible(visible);
}

void Level::setRenderOrder(int order) {
  this->levelPainter.setOrder(order);

  for (std::size_t i = 0; i < this->decorators.size(); i++)
    this->decorators[i]->setOrder(order + 1 + static_cast<int>(i));

  for (std::size_t i = 0; i < this->obstacles.size(); i++)
    this->obstacles[i]->setOrder(order + 1000 + static_cast<int>(i));

  for (std::size_t i = 0; i < this->cars.size(); i++)
    this->cars[i]->setOrder(order + 2000 + static_cast<int>(i));

  for (std::size_t i = 0; i < this->npcs.size(); i++)
    this->npcs[i]->setOrder(order + 3000 + static_cast<int>(i));
}

const LevelAsset &Level::getAsset() const { return this->asset; }

Vec2 Level::getSpawnPoint(const Vec2 &from) const {
  const std::vector<Vec2> &spawns = this->asset.getSpawns();
  if (spawns.empty())
    return from;

  Vec2 closest = spawns.front();
  const Vec2 firstDelta = closest - from;
  float bestDistance = firstDelta.getX() * firstDelta.getX() +
                       firstDelta.getY() * firstDelta.getY();

  for (const Vec2 &spawn : spawns) {
    const Vec2 delta = spawn - from;
    const float distance =
        delta.getX() * delta.getX() + delta.getY() * delta.getY();

    if (distance >= bestDistance)
      continue;

    closest = spawn;
    bestDistance = distance;
  }

  return closest;
}

void Level::updateRespawnPoint(const Vec2 &from) {
  this->respawnPoint = this->getSpawnPoint(from);
}

float Level::getBottom() const {
  return static_cast<float>(this->asset.getY() + this->asset.getHeight());
}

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

} // namespace celeste::game
