#include "game/map/room.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/physics/world2d.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/npc/bird_npc.h"
#include "game/entity/bridge/bridge.h"
#include "game/entity/checkpoint.h"
#include "game/entity/decorator/decorator.h"
#include "game/entity/npc/npc00_granny.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/entity/obstacle/platform.h"
#include "game/entity/obstacle/spikes.h"
#include "game/entity/player/player.h"
#include "game/entity/vehicle/car.h"
#include "game/event/room_activated.h"
#include "game/map/level_loader.h"
#include "game/map/trigger.h"
#include "game/render/render_layer.h"

#include <algorithm>
#include <cstdio>
#include <utility>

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

} // namespace

Room::Room(const LevelAsset &asset, Scene &scene)
    : asset(asset), scene(scene), terrain(asset) {
  this->cameraOffset = {asset.getCameraOffsetX() * CAMERA_OFFSET_X_INTERVAL,
                        asset.getCameraOffsetY() * CAMERA_OFFSET_Y_INTERVAL};
  this->updateRespawnPoint(
      {static_cast<float>(this->asset.getX()),
       static_cast<float>(this->asset.getY() + this->asset.getHeight())});

  TextureAtlas *atlas =
      this->scene.getAssets().load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return;

  if (!this->levelPainter.load(this->scene.getAssets(), this->asset, *atlas))
    std::fprintf(stderr, "LevelPainter 加载失败\n");

  this->backgroundPainter = std::make_unique<LevelPainterLayer>(
      this->levelPainter,
      this->scene
          .getRenderLayer(static_cast<int>(GameRenderLayer::Gameplay))
          .getCanvasSpace(),
      false, 0);
  this->foregroundPainter = std::make_unique<LevelPainterLayer>(
      this->levelPainter,
      this->scene
          .getRenderLayer(static_cast<int>(GameRenderLayer::Gameplay))
          .getCanvasSpace(),
      true, 0);

  const float left = static_cast<float>(this->asset.getX());
  const float top = static_cast<float>(this->asset.getY());
  const float width = static_cast<float>(this->asset.getWidth());
  const float height = static_cast<float>(this->asset.getHeight());
  this->backgroundPainter->setClipRect(left, top, width, height);
  this->foregroundPainter->setClipRect(left, top, width, height);

}

Room::~Room() = default;

void Room::clipEntity(entity::Entity2D &entity) {
  entity.setClipRect(static_cast<float>(this->asset.getX()),
                     static_cast<float>(this->asset.getY()),
                     static_cast<float>(this->asset.getWidth()),
                     static_cast<float>(this->asset.getHeight()));
}

void Room::activateEntities() {
  PhysicsWorld2D &world = this->scene.getPhysicsSpace().getWorld2D();

  for (Car *car : this->getEntities<Car>())
    car->activate(world);

  for (Obstacle *obstacle : this->getEntities<Obstacle>())
    obstacle->getBody()->attach(world);

  for (Checkpoint *checkpoint : this->getEntities<Checkpoint>())
    checkpoint->onRoomActivated(this->asset.getName());

  for (Bridge *bridge : this->getEntities<Bridge>())
    bridge->activate(world);

  event::EventManager *events =
      this->scene.getService<event::EventManager>();
  if (events != nullptr)
    events->emit(RoomActivatedEvent(*this));
}

void Room::deactivateEntities() {
  for (Bridge *bridge : this->getEntities<Bridge>())
    bridge->deactivate();

  for (Obstacle *obstacle : this->getEntities<Obstacle>())
    obstacle->getBody()->detach();

  for (Car *car : this->getEntities<Car>())
    car->deactivate();
}

void Room::activate() {
  if (this->active)
    return;

  this->terrain.activate(this->scene);
  this->cameraOffset = {this->asset.getCameraOffsetX() * CAMERA_OFFSET_X_INTERVAL,
                        this->asset.getCameraOffsetY() * CAMERA_OFFSET_Y_INTERVAL};
  this->active = true;

  if (this->entitiesLoaded)
    this->activateEntities();
}

void Room::deactivate() {
  if (!this->active)
    return;

  if (this->entitiesLoaded)
    this->deactivateEntities();

  this->terrain.deactivate();
  this->active = false;
}

void Room::loadEntities() {
  if (this->entitiesLoaded)
    return;

  this->entitiesLoaded = true;
  LevelLoader::spawn(*this);
}

void Room::unloadEntities() {
  if (!this->entitiesLoaded)
    return;

  if (this->active)
    this->deactivateEntities();

  this->pendingDespawns.clear();
  std::vector<entity::Entity2D *> loaded = std::move(this->entities);
  this->entities.clear();
  this->triggers.clear();
  this->entitiesLoaded = false;

  for (entity::Entity2D *entity : loaded)
    this->scene.destroyEntity(*entity);
}

void Room::reload() {
  this->unloadEntities();
  this->loadEntities();

  if (this->active)
    this->activateEntities();
}

bool Room::isPendingDespawn(const entity::Entity2D &entity) const {
  return std::find(this->pendingDespawns.begin(),
                   this->pendingDespawns.end(),
                   &entity) != this->pendingDespawns.end();
}

void Room::flushDespawns() {
  while (!this->pendingDespawns.empty()) {
    const std::vector<entity::Entity2D *> pending =
        std::move(this->pendingDespawns);
    this->pendingDespawns.clear();

    for (entity::Entity2D *entity : pending) {
      const auto it =
          std::find(this->entities.begin(), this->entities.end(), entity);
      if (it == this->entities.end())
        continue;

      this->entities.erase(it);
      this->scene.destroyEntity(*entity);
    }
  }
}

void Room::despawn(entity::Entity2D &entity) {
  const auto it =
      std::find(this->entities.begin(), this->entities.end(), &entity);
  if (it == this->entities.end() || this->isPendingDespawn(entity))
    return;

  if (Platform *platform = dynamic_cast<Platform *>(&entity)) {
    for (Spikes *spikes : this->getEntities<Spikes>())
      if (spikes->isAttachedTo(*platform))
        this->despawn(*spikes);
  }

  this->pendingDespawns.push_back(&entity);
}

void Room::addTerrainNeighbor(const LevelAsset &neighbor) {
  this->terrain.addNeighbor(neighbor);
}

void Room::addTrigger(std::unique_ptr<Trigger> trigger) {
  if (trigger == nullptr)
    return;

  this->triggers.push_back(std::move(trigger));
}

bool Room::isSolid(int col, int row) const {
  return this->terrain.isSolid(col, row);
}

bool Room::isSolidAt(int worldX, int worldY) const {
  return this->terrain.isSolidAt(worldX, worldY);
}

SurfaceType Room::getSurfaceAt(const Vec2 &point) const {
  return this->terrain.getSurfaceAt(point);
}

SurfaceType Room::getStepSurface(const Vec2 &foot, float halfWidth) const {
  constexpr float STEP_PROBE_DEPTH = 4.0f;
  const Vec2 points[] = {
      {foot.getX(), foot.getY() + STEP_PROBE_DEPTH},
      {foot.getX() - halfWidth, foot.getY() + STEP_PROBE_DEPTH},
      {foot.getX() + halfWidth, foot.getY() + STEP_PROBE_DEPTH},
  };

  for (const Vec2 &point : points) {
    const SurfaceType surface = this->terrain.getSurfaceAt(point);
    if (surface != SurfaceType::None)
      return surface;
  }

  const std::vector<Bridge *> bridges = this->getEntities<Bridge>();
  for (const Vec2 &point : points)
    for (Bridge *bridge : bridges)
      if (bridge->isDeckAt(point))
        return SurfaceType::Bridge;

  return SurfaceType::None;
}

void Room::update(float dt, Player &player) {
  if (!this->active)
    return;

  player.clearCameraAnchor();
  if (!player.isDead())
    for (const std::unique_ptr<Trigger> &trigger : this->triggers)
      trigger->update(player);

  for (Car *car : this->getEntities<Car>())
    car->update(dt);

  for (Obstacle *obstacle : this->getEntities<Obstacle>()) {
    if (this->isPendingDespawn(*obstacle))
      continue;

    if (!player.isDead())
      obstacle->checkTrigger(player);
    obstacle->update(dt);
  }

  for (Decorator *decorator : this->getEntities<Decorator>())
    decorator->update(dt);

  for (NPC00Granny *npc : this->getEntities<NPC00Granny>())
    npc->update(dt);

  for (BirdNPC *bird : this->getEntities<BirdNPC>())
    bird->update(dt);

  for (Bridge *bridge : this->getEntities<Bridge>())
    bridge->update(dt);

  this->levelPainter.update(dt);
  this->flushDespawns();
}

void Room::updateVisuals(float dt) {
  if (!this->active)
    return;

  for (BirdNPC *bird : this->getEntities<BirdNPC>())
    bird->updateVisuals(dt);
}

void Room::present(float alpha) {
  for (Obstacle *obstacle : this->getEntities<Obstacle>())
    obstacle->present(alpha);

  for (Decorator *decorator : this->getEntities<Decorator>())
    decorator->present(alpha);
}

void Room::setVisible(bool visible) {
  if (this->backgroundPainter != nullptr)
    this->backgroundPainter->setVisible(visible);
  if (this->foregroundPainter != nullptr)
    this->foregroundPainter->setVisible(visible);

  for (entity::Entity2D *entity : this->entities)
    entity->setVisible(visible);
}

void Room::setRenderOrder(int order) {
  this->renderOrder = order;
  if (this->backgroundPainter != nullptr)
    this->backgroundPainter->setOrder(order);
  if (this->foregroundPainter != nullptr)
    this->foregroundPainter->setOrder(order);
}

const LevelAsset &Room::getAsset() const { return this->asset; }

Vec2 Room::getSpawnPoint(const Vec2 &from) const {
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

void Room::updateRespawnPoint(const Vec2 &from) {
  this->respawnPoint = this->getSpawnPoint(from);
}

float Room::getBottom() const {
  return static_cast<float>(this->asset.getY() + this->asset.getHeight());
}

Vec2 Room::getCameraOffset() const {
  return this->cameraOffset;
}

void Room::setCameraOffset(const Vec2 &offset) {
  this->cameraOffset = offset;
}

float Room::getCameraBoundsHeight() const {
  const int height = this->asset.getHeight();
  if (height == LEGACY_LEVEL_HEIGHT)
    return static_cast<float>(NORMALIZED_LEVEL_HEIGHT);
  return static_cast<float>(height);
}

} // namespace celeste::game
