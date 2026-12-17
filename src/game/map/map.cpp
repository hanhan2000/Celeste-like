#include "game/map/map.h"

#include "engine/particle/particle_manager.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/level.h"
#include "game/particle/particle_types.h"

#include <cstddef>
#include <memory>

Map::Map(const MapAsset &mapAsset, AssetManager &assetManager,
         TextureAtlas &textureAtlas, ParticleManager &particles,
         const ParticleTypes &particleTypes)
    : player(assetManager) {
  this->physics.addBody(this->player.getBody());

  this->levels.resize(mapAsset.getLevels().size());
  for (std::size_t i = 0; i < mapAsset.getLevels().size(); ++i)
    this->levels[i] = std::make_unique<Level>(
        mapAsset.getLevels().at(i), assetManager, textureAtlas, particles,
        particleTypes);

  this->connectAdjacentLevels();
  this->setActiveLevel(*this->levels[1]);
}

Map::~Map() {
  if (this->activeLevel != nullptr)
    this->activeLevel->deactivate(this->physics);
}

bool Map::areAdjacent(const LevelAsset &a, const LevelAsset &b) {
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

void Map::connectAdjacentLevels() {
  for (std::size_t i = 0; i < this->levels.size(); ++i) {
    if (!this->levels[i])
      continue;

    for (std::size_t j = i + 1; j < this->levels.size(); ++j) {
      if (!this->levels[j])
        continue;

      const LevelAsset &a = this->levels[i]->getAsset();
      const LevelAsset &b = this->levels[j]->getAsset();
      if (!Map::areAdjacent(a, b))
        continue;

      this->levels[i]->addTerrainNeighbor(b);
      this->levels[j]->addTerrainNeighbor(a);
    }
  }
}

void Map::setActiveLevel(Level &level) {
  if (this->activeLevel == &level)
    return;

  if (this->activeLevel != nullptr)
    this->activeLevel->deactivate(this->physics);

  this->activeLevel = &level;
  this->physics.setTerrian(this->activeLevel);
  this->activeLevel->activate(this->physics);
}

Level *Map::findAdjacentLevel(const LevelAsset &from, ExitSide side) const {
  for (const auto &level : this->levels) {
    if (!level || level.get() == this->activeLevel)
      continue;

    const LevelAsset &asset = level->getAsset();
    const int fromTop = from.getY();
    const int fromBottom = fromTop + from.getHeight();
    const int fromLeft = from.getX();
    const int fromRight = fromLeft + from.getWidth();
    const int top = asset.getY();
    const int bottom = top + asset.getHeight();
    const int left = asset.getX();
    const int right = left + asset.getWidth();

    const bool overlapsY = fromTop < bottom && top < fromBottom;
    const bool overlapsX = fromLeft < right && left < fromRight;

    if (side == ExitSide::Left &&
        right == fromLeft && overlapsY)
      return level.get();

    if (side == ExitSide::Right &&
        left == fromRight && overlapsY)
      return level.get();

    if (side == ExitSide::Up &&
        bottom == fromTop && overlapsX)
      return level.get();

    if (side == ExitSide::Down &&
        top == fromBottom && overlapsX)
      return level.get();
  }

  return nullptr;
}

bool Map::isInsideTarget(const LevelAsset &target, ExitSide side,
                         const Vec2 &center) {
  const float left = static_cast<float>(target.getX());
  const float top = static_cast<float>(target.getY());
  const float right = left + static_cast<float>(target.getWidth());
  const float bottom = top + static_cast<float>(target.getHeight());

  if (center.getX() < left || center.getX() > right ||
      center.getY() < top || center.getY() > bottom)
    return false;

  if (side == ExitSide::Left)
    return center.getX() <=
           right - Map::TRANSITION_TRIGGER_DEPTH;
  if (side == ExitSide::Right)
    return center.getX() >=
           left + Map::TRANSITION_TRIGGER_DEPTH;
  if (side == ExitSide::Up)
    return center.getY() <=
           bottom - Map::TRANSITION_TRIGGER_DEPTH;

  return center.getY() >= top + Map::TRANSITION_TRIGGER_DEPTH;
}

bool Map::tryBeginTransition() {
  const LevelAsset &asset = this->activeLevel->getAsset();
  const Vec2 center = this->player.getCenter();
  Body2D *body = this->player.getBody();
  Level *target = nullptr;
  const ExitSide sides[] = {ExitSide::Left, ExitSide::Right, ExitSide::Up,
                            ExitSide::Down};

  for (ExitSide side : sides) {
    Level *candidate = this->findAdjacentLevel(asset, side);
    if (candidate == nullptr)
      continue;

    if (!Map::isInsideTarget(candidate->getAsset(), side, center))
      continue;

    target = candidate;
    break;
  }

  if (target == nullptr)
    return false;

  this->savedPlayerMode = body->getMode();
  this->savedPlayerGrounded = body->getGrounded();
  body->setMode(BodyMode::STATIC);

  this->setActiveLevel(*target);
  this->transitioning = true;
  return true;
}

void Map::update(float dt) {
  if (!this->transitioning) {
    this->player.update(dt);
    this->physics.step(dt);
    this->tryBeginTransition();
  } else {
    this->physics.step(dt);
  }

  this->activeLevel->update(dt, this->player);

  if (!this->transitioning)
    this->player.lastUpdate(dt);
}

void Map::render(Paint &paint, const Vec2 &viewPosition,
                 const Vec2 &viewSize) {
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

    if (right <= viewLeft || left >= viewRight || bottom <= viewTop ||
        top >= viewBottom)
      continue;

    level->render(paint);
  }

  this->player.draw(paint);
}

void Map::finishTransition() {
  if (!this->transitioning)
    return;

  Body2D *body = this->player.getBody();
  body->setMode(this->savedPlayerMode);
  body->setGrounded(this->savedPlayerGrounded);
  this->transitioning = false;
}

bool Map::isTransitioning() const { return this->transitioning; }

Player &Map::getPlayer() { return this->player; }

Level &Map::getCurrentLevel() { return *this->activeLevel; }
