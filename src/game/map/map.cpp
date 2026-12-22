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

enum class ExitSide { Left, Right, Up, Down };

constexpr float TRANSITION_TRIGGER_DEPTH = 2.0f;
constexpr float LEVEL_SWITCH_DURATION = 0.65f;
constexpr float FALL_DEATH_MARGIN = 4.0f;

bool areAdjacent(const LevelAsset &a, const LevelAsset &b) {
  const int aRight = a.getX() + a.getWidth();
  const int aBottom = a.getY() + a.getHeight();
  const int bRight = b.getX() + b.getWidth();
  const int bBottom = b.getY() + b.getHeight();

  const bool overlapsX = a.getX() < bRight && b.getX() < aRight;
  const bool overlapsY = a.getY() < bBottom && b.getY() < aBottom;

  const bool sideBySide =
      (aRight == b.getX() || bRight == a.getX()) && overlapsY;
  const bool stacked =
      (aBottom == b.getY() || bBottom == a.getY()) && overlapsX;

  return sideBySide || stacked;
}

void connectAdjacentLevels(std::vector<std::unique_ptr<Level>> &levels) {
  for (std::size_t i = 0; i < levels.size(); ++i) {
    if (!levels[i])
      continue;

    for (std::size_t j = i + 1; j < levels.size(); ++j) {
      if (!levels[j])
        continue;

      const LevelAsset &a = levels[i]->getAsset();
      const LevelAsset &b = levels[j]->getAsset();
      if (!areAdjacent(a, b))
        continue;

      levels[i]->addTerrainNeighbor(b);
      levels[j]->addTerrainNeighbor(a);
    }
  }
}

void setActiveLevel(Level *&activeLevel, Level &level) {
  if (activeLevel == &level)
    return;

  if (activeLevel != nullptr)
    activeLevel->deactivate();

  activeLevel = &level;
  activeLevel->activate();
}

Level *findAdjacentLevel(const std::vector<std::unique_ptr<Level>> &levels,
                         const Level *activeLevel, const LevelAsset &from,
                         ExitSide side, const Vec2 &center) {
  const int fromLeft = from.getX();
  const int fromTop = from.getY();
  const int fromRight = fromLeft + from.getWidth();
  const int fromBottom = fromTop + from.getHeight();

  for (const auto &level : levels) {
    if (!level || level.get() == activeLevel)
      continue;

    const LevelAsset &asset = level->getAsset();
    if (!areAdjacent(from, asset))
      continue;

    const int left = asset.getX();
    const int top = asset.getY();
    const int right = left + asset.getWidth();
    const int bottom = top + asset.getHeight();

    const bool coversY = center.getY() > static_cast<float>(top) &&
                         center.getY() < static_cast<float>(bottom);
    const bool coversX = center.getX() > static_cast<float>(left) &&
                         center.getX() < static_cast<float>(right);

    if (side == ExitSide::Left && right == fromLeft && coversY)
      return level.get();

    if (side == ExitSide::Right && left == fromRight && coversY)
      return level.get();

    if (side == ExitSide::Up && bottom == fromTop && coversX)
      return level.get();

    if (side == ExitSide::Down && top == fromBottom && coversX)
      return level.get();
  }

  return nullptr;
}

bool isInsideTarget(const LevelAsset &target, ExitSide side,
                    const Vec2 &center) {
  const float left = static_cast<float>(target.getX());
  const float top = static_cast<float>(target.getY());
  const float right = left + static_cast<float>(target.getWidth());
  const float bottom = top + static_cast<float>(target.getHeight());

  if (center.getX() < left || center.getX() > right || center.getY() < top ||
      center.getY() > bottom)
    return false;

  if (side == ExitSide::Left)
    return center.getX() <= right - TRANSITION_TRIGGER_DEPTH;
  if (side == ExitSide::Right)
    return center.getX() >= left + TRANSITION_TRIGGER_DEPTH;
  if (side == ExitSide::Up)
    return center.getY() <= bottom - TRANSITION_TRIGGER_DEPTH;

  return center.getY() >= top + TRANSITION_TRIGGER_DEPTH;
}

Level *findExitTarget(const std::vector<std::unique_ptr<Level>> &levels,
                      const Level *activeLevel, const Vec2 &center) {
  const LevelAsset &asset = activeLevel->getAsset();
  const ExitSide sides[] = {ExitSide::Left, ExitSide::Right, ExitSide::Up,
                            ExitSide::Down};

  for (ExitSide side : sides) {
    Level *candidate =
        findAdjacentLevel(levels, activeLevel, asset, side, center);
    if (candidate == nullptr)
      continue;

    if (!isInsideTarget(candidate->getAsset(), side, center))
      continue;

    return candidate;
  }

  return nullptr;
}

} // namespace

Map::Map(const MapAsset &mapAsset, Scene &scene,
         const std::string &startLevel) {
  this->player = &scene.createEntity<Player>();

  this->levels.resize(mapAsset.getLevels().size());
  for (std::size_t i = 0; i < mapAsset.getLevels().size(); ++i)
    this->levels[i] = std::make_unique<Level>(
        mapAsset.getLevels().at(i), scene);

  connectAdjacentLevels(this->levels);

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
  const bool leftOpen = findAdjacentLevel(
                            this->levels, this->activeLevel, asset,
                            ExitSide::Left, center) != nullptr;
  const bool rightOpen = findAdjacentLevel(
                             this->levels, this->activeLevel, asset,
                             ExitSide::Right, center) != nullptr;
  const bool upOpen = findAdjacentLevel(
                          this->levels, this->activeLevel, asset,
                          ExitSide::Up, center) != nullptr;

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
      Level *target = findExitTarget(this->levels, this->activeLevel,
                                     player.getCenter());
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
