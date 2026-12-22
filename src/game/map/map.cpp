#include "game/map/map.h"

#include "engine/scene/scene.h"
#include "game/asset/map_asset.h"
#include "game/entity/player.h"
#include "game/map/level.h"

#include <cstddef>
#include <memory>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::scene;

namespace {

constexpr float LEVEL_SWITCH_DURATION = 0.65f;
constexpr float FALL_DEATH_MARGIN = 4.0f;

void setActiveLevel(Level *&activeLevel, Level &level) {
  if (activeLevel == &level)
    return;

  if (activeLevel != nullptr)
    activeLevel->deactivate();

  activeLevel = &level;
  activeLevel->activate();
}

} // namespace

Map::Map(const MapAsset &mapAsset, Scene &scene,
         const std::string &startLevel)
    : layout(mapAsset) {
  this->player = &scene.createEntity<Player>();

  this->levels.resize(mapAsset.getLevels().size());
  for (std::size_t i = 0; i < mapAsset.getLevels().size(); ++i)
    this->levels[i] = std::make_unique<Level>(
        mapAsset.getLevels().at(i), scene);

  for (const auto &level : this->levels) {
    for (const LevelAsset *neighbor :
         this->layout.getNeighbors(level->getAsset()))
      level->addTerrainNeighbor(*neighbor);
  }

  for (std::size_t i = 0; i < this->levels.size(); i++)
    this->levels[i]->setRenderOrder(100 + static_cast<int>(i) * 100000);

  Level *start = nullptr;
  if (!this->levels.empty()) {
    const std::size_t defaultIndex = this->levels.size() > 1 ? 1 : 0;
    start = this->levels[defaultIndex].get();
  }

  if (!startLevel.empty()) {
    for (const auto &level : this->levels) {
      if (level->getAsset().getName() != startLevel)
        continue;
      start = level.get();
      break;
    }
  }

  if (start != nullptr) {
    start->loadEntities();
    setActiveLevel(this->activeLevel, *start);
    this->syncPlayerLevelBounds();
  }

  Player &player = *this->player;
  player.setOrder(100000000);

  if (this->activeLevel == nullptr)
    return;

  const Vec2 respawn = this->activeLevel->getRespawnPoint();
  const Vec2 size = player.getBody()->getBoundsSize();
  player.getBody()->setPosition(
      {respawn.getX() - size.getX() * .5f, respawn.getY() - size.getY()});
  player.getBody()->resetInterpolation();
}

Map::~Map() {
  if (this->activeLevel != nullptr)
    this->activeLevel->deactivate();

  for (const auto &level : this->levels)
    level->unloadEntities();
}

void Map::update(float dt) {
  Player &player = *this->player;

  if (this->levelSwitching) {
    this->levelSwitchElapsed += dt;

    if (this->levelSwitchElapsed >= LEVEL_SWITCH_DURATION) {
      Body2D *body = player.getBody();

      body->setMode(this->savedPlayerMode);

      this->levelSwitchElapsed = 0.0f;
      this->levelSwitching = false;

      if (this->previousLevel != nullptr) {
        this->previousLevel->unloadEntities();
        this->previousLevel = nullptr;
      }
    }
  }

  if (!this->levelSwitching)
    player.update(dt);
}

void Map::updateVisuals(float dt) {
  if (this->activeLevel != nullptr)
    this->activeLevel->updateVisuals(dt);
}

Level *Map::findLevel(const LevelAsset &asset) const {
  for (const auto &level : this->levels) {
    if (&level->getAsset() == &asset)
      return level.get();
  }

  return nullptr;
}

void Map::syncPlayerLevelBounds() {
  if (this->player == nullptr || this->activeLevel == nullptr)
    return;

  const LevelAsset &asset = this->activeLevel->getAsset();
  this->player->setLevelBounds(
      {static_cast<float>(asset.getX()), static_cast<float>(asset.getY())},
      {static_cast<float>(asset.getX() + asset.getWidth()),
       static_cast<float>(asset.getY() + asset.getHeight())});
}

void Map::enforcePlayerBounds(Player &player) {
  if (this->activeLevel == nullptr || player.isDead())
    return;

  const LevelAsset &asset = this->activeLevel->getAsset();
  const Vec2 center = player.getCenter();
  const bool leftOpen = this->layout.findNeighbor(
                            asset, MapLayout::Side::Left, center) != nullptr;
  const bool rightOpen = this->layout.findNeighbor(
                             asset, MapLayout::Side::Right, center) != nullptr;
  const bool upOpen = this->layout.findNeighbor(
                          asset, MapLayout::Side::Up, center) != nullptr;

  const float left = static_cast<float>(asset.getX());
  const float top = static_cast<float>(asset.getY());
  const float right = left + static_cast<float>(asset.getWidth());

  Body2D &body = *player.getBody();
  const AABB2D bounds = body.getBounds();
  Vec2 position = body.getPosition();
  Vec2 &velocity = player.getController().getVelocity();
  bool clamped = false;

  if (!leftOpen && bounds.min.getX() < left) {
    position.setX(position.getX() + left - bounds.min.getX());
    if (velocity.getX() < 0.0f)
      velocity.setX(0.0f);
    clamped = true;
  }

  if (!rightOpen && bounds.max.getX() > right) {
    position.setX(position.getX() - (bounds.max.getX() - right));
    if (velocity.getX() > 0.0f)
      velocity.setX(0.0f);
    clamped = true;
  }

  if (!upOpen && bounds.min.getY() < top) {
    position.setY(position.getY() + top - bounds.min.getY());
    if (velocity.getY() < 0.0f)
      velocity.setY(0.0f);
    clamped = true;
  }

  if (clamped)
    body.setPosition(position);
}

void Map::postPhysics(float dt) {
  Player &player = *this->player;

  if (!player.isDead()) {
    if (!this->levelSwitching) {
      const LevelAsset *targetAsset = this->layout.findExitTarget(
          this->activeLevel->getAsset(), player.getCenter());
      Level *target =
          targetAsset != nullptr ? this->findLevel(*targetAsset) : nullptr;
      if (target != nullptr) {
        player.onTransition();

        Body2D *body = player.getBody();

        this->savedPlayerMode = body->getMode();
        body->setMode(BodyMode::Static);

        target->updateRespawnPoint(player.getFoot());
        target->loadEntities();
        this->previousLevel = this->activeLevel;
        setActiveLevel(this->activeLevel, *target);
        this->syncPlayerLevelBounds();

        this->levelSwitchElapsed = 0.0f;
        this->levelSwitching = true;
      }
    }

    if (player.getBody()->getBounds().min.getY() >
        this->activeLevel->getBottom() + FALL_DEATH_MARGIN)
      player.die();

    this->enforcePlayerBounds(player);
  }

  this->activeLevel->update(dt, player);

  if (player.isDead())
    return;

  player.lastUpdate(dt);
}

void Map::present(float alpha) {
  Player &player = *this->player;

  player.present(alpha);
  this->activeLevel->present(alpha);
}

void Map::updateVisibility(const Vec2 &viewPosition, const Vec2 &viewSize) {
  const float viewLeft = viewPosition.getX();
  const float viewTop = viewPosition.getY();
  const float viewRight = viewLeft + viewSize.getX();
  const float viewBottom = viewTop + viewSize.getY();

  for (const auto &level : this->levels) {
    if (!level)
      continue;

    const LevelAsset &asset = level->getAsset();
    const float left = static_cast<float>(asset.getX());
    const float top = static_cast<float>(asset.getY());
    const float right = left + static_cast<float>(asset.getWidth());
    const float bottom = top + static_cast<float>(asset.getHeight());

    const bool visible = !(right <= viewLeft || left >= viewRight ||
                           bottom <= viewTop || top >= viewBottom);
    level->setVisible(visible);
  }
}

bool Map::isSwitchingLevel() const { return this->levelSwitching; }

void Map::reloadCurrentLevel() {
  if (this->previousLevel != nullptr) {
    this->previousLevel->unloadEntities();
    this->previousLevel = nullptr;
  }

  if (this->activeLevel != nullptr)
    this->activeLevel->reload();
}

Player &Map::getPlayer() { return *this->player; }

Level &Map::getCurrentLevel() { return *this->activeLevel; }

const Level &Map::getCurrentLevel() const { return *this->activeLevel; }

} // namespace celeste::game
