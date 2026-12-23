#include "game/map/level.h"

#include "engine/core/camera.h"
#include "engine/event/event_manager.h"
#include "engine/scene/scene.h"
#include "game/asset/map_asset.h"
#include "game/entity/player/player.h"
#include "game/event/room_transition.h"
#include "game/map/room.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cstddef>
#include <memory>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::core;
using namespace celeste::physics;
using namespace celeste::scene;

namespace {

constexpr float LEVEL_SWITCH_DURATION = 0.65f;
constexpr float PLAYER_TRANSITION_SPEED = 60.0f;
constexpr float FALL_DEATH_MARGIN = 4.0f;

void setActiveRoom(Room *&activeRoom, Room &room) {
  if (activeRoom == &room)
    return;

  if (activeRoom != nullptr)
    activeRoom->deactivate();

  activeRoom = &room;
  activeRoom->activate();
}

float moveToward(float from, float to, float step) {
  if (from < to)
    return std::min(from + step, to);
  return std::max(from - step, to);
}

Vec2 directionOf(MapLayout::Side side) {
  if (side == MapLayout::Side::Left)
    return {-1.0f, 0.0f};
  if (side == MapLayout::Side::Right)
    return {1.0f, 0.0f};
  if (side == MapLayout::Side::Up)
    return {0.0f, -1.0f};
  return {0.0f, 1.0f};
}

bool isInTransitionBounds(const Vec2 &position, const Room &room,
                          const Vec2 &direction) {
  const LevelAsset &asset = room.getAsset();
  const float left = static_cast<float>(asset.getX());
  const float top = static_cast<float>(asset.getY());
  const float right = left + static_cast<float>(asset.getWidth());
  const float bottom = top + room.getCameraBoundsHeight();

  const Vec2 pad =
      direction.getY() > 0.0f ? direction * 12.0f : direction * 4.0f;
  const float padLeft = std::max(pad.getX(), 0.0f);
  const float padRight = std::max(-pad.getX(), 0.0f);
  const float padTop = std::max(pad.getY(), 0.0f);
  const float padBottom = std::max(-pad.getY(), 0.0f);

  return position.getX() >= left + padLeft &&
         position.getX() < right - padRight &&
         position.getY() >= top + padTop &&
         position.getY() < bottom - padBottom;
}

Vec2 computeTransitionTargetFoot(const Room &room, const Vec2 &foot,
                                 const Vec2 &direction) {
  const LevelAsset &asset = room.getAsset();
  const float bottom =
      static_cast<float>(asset.getY()) + room.getCameraBoundsHeight();
  Vec2 target = foot;

  if (direction.getX() != 0.0f) {
    while (target.getY() >= bottom)
      target.setY(target.getY() - 1.0f);
  }

  while (!isInTransitionBounds(target, room, direction))
    target += direction;

  return target;
}

} // namespace

Level::Level(const MapAsset &mapAsset, Scene &scene, Camera2D &camera,
             const std::string &startRoomName)
    : camera(camera), layout(mapAsset) {
  this->player = &scene.createEntity<Player>();

  this->rooms.resize(mapAsset.getLevels().size());
  for (std::size_t i = 0; i < mapAsset.getLevels().size(); ++i)
    this->rooms[i] = std::make_unique<Room>(
        mapAsset.getLevels().at(i), scene);

  for (const auto &room : this->rooms) {
    for (const LevelAsset *neighbor :
         this->layout.getNeighbors(room->getAsset()))
      room->addTerrainNeighbor(*neighbor);
  }

  for (std::size_t i = 0; i < this->rooms.size(); i++)
    this->rooms[i]->setRenderOrder(100 + static_cast<int>(i) * 100000);

  Room *start = nullptr;
  if (!this->rooms.empty()) {
    start = this->rooms.front().get();
  }

  if (!startRoomName.empty()) {
    for (const auto &room : this->rooms) {
      if (room->getAsset().getName() != startRoomName)
        continue;
      start = room.get();
      break;
    }
  }

  if (start != nullptr) {
    start->loadEntities();
    setActiveRoom(this->activeRoom, *start);
    this->syncPlayerLevelBounds();
  }

  Player &player = *this->player;
  player.setOrder(PlayerRenderOrder);

  if (this->activeRoom == nullptr)
    return;

  const Vec2 respawn = this->activeRoom->getRespawnPoint();
  const Vec2 size = player.getBody()->getBoundsSize();
  player.getBody()->setPosition(
      {respawn.getX() - size.getX() * .5f, respawn.getY() - size.getY()});
  player.getBody()->resetInterpolation();
}

Level::~Level() {
  if (this->activeRoom != nullptr)
    this->activeRoom->deactivate();

  for (const auto &room : this->rooms)
    room->unloadEntities();
}

void Level::update(float dt) {
  if (this->levelSwitching) {
    this->levelSwitchElapsed += dt;
    return;
  }

  this->player->update(dt);
}

void Level::updateVisuals(float dt) {
  if (this->activeRoom != nullptr)
    this->activeRoom->updateVisuals(dt);
}

Room *Level::findRoom(const LevelAsset &asset) const {
  for (const auto &room : this->rooms) {
    if (&room->getAsset() == &asset)
      return room.get();
  }

  return nullptr;
}

void Level::syncPlayerLevelBounds() {
  if (this->player == nullptr || this->activeRoom == nullptr)
    return;

  const LevelAsset &asset = this->activeRoom->getAsset();
  this->player->setLevelBounds(
      {static_cast<float>(asset.getX()), static_cast<float>(asset.getY())},
      {static_cast<float>(asset.getX() + asset.getWidth()),
       static_cast<float>(asset.getY() + asset.getHeight())});
}

void Level::enforcePlayerBounds(Player &player) {
  if (this->activeRoom == nullptr || player.isDead())
    return;

  const LevelAsset &asset = this->activeRoom->getAsset();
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

void Level::postPhysics(float dt) {
  Player &player = *this->player;

  if (this->levelSwitching) {
    Body2D *body = player.getBody();
    const float step = PLAYER_TRANSITION_SPEED * dt;
    Vec2 position = body->getPosition();
    position.setX(moveToward(position.getX(),
                             this->transitionTargetPosition.getX(), step));
    position.setY(moveToward(position.getY(),
                             this->transitionTargetPosition.getY(), step));
    body->setPosition(position);

    const bool reached =
        position.getX() == this->transitionTargetPosition.getX() &&
        position.getY() == this->transitionTargetPosition.getY();
    if (this->levelSwitchElapsed >= LEVEL_SWITCH_DURATION && reached) {
      body->setMode(this->savedPlayerMode);
      this->levelSwitchElapsed = 0.0f;
      this->levelSwitching = false;

      if (this->previousRoom != nullptr) {
        this->previousRoom->unloadEntities();
        this->previousRoom = nullptr;
      }
    }
  } else if (!player.isDead()) {
    const Vec2 center = player.getCenter();
    MapLayout::Side side = MapLayout::Side::Down;
    const LevelAsset *targetAsset = this->layout.findExitTarget(
        this->activeRoom->getAsset(), center, side);
    Room *target =
        targetAsset != nullptr ? this->findRoom(*targetAsset) : nullptr;

    if (target != nullptr) {
      const Vec2 direction = directionOf(side);
      const Vec2 foot = player.getFoot();
      const Vec2 targetFoot =
          computeTransitionTargetFoot(*target, foot, direction);
      const Vec2 footOffset = foot - player.getBody()->getPosition();

      player.onTransition();

      Body2D *body = player.getBody();
      this->savedPlayerMode = body->getMode();
      body->setMode(BodyMode::Static);

      target->updateRespawnPoint(foot);
      target->loadEntities();
      this->transitionTargetFoot = targetFoot;
      this->transitionTargetPosition = targetFoot - footOffset;
      this->previousRoom = this->activeRoom;
      setActiveRoom(this->activeRoom, *target);
      this->syncPlayerLevelBounds();

      this->camera.setBounds(
          static_cast<float>(targetAsset->getX()),
          static_cast<float>(targetAsset->getY()),
          static_cast<float>(targetAsset->getWidth()),
          target->getCameraBoundsHeight());
      this->camera.transition(this->transitionTargetFoot,
                              target->getCameraOffset(), LEVEL_SWITCH_DURATION);

      this->levelSwitchElapsed = 0.0f;
      this->levelSwitching = true;

      Scene *scene = player.getScene();
      event::EventManager *events =
          scene != nullptr ? scene->getService<event::EventManager>() : nullptr;
      if (events != nullptr)
        events->emit(RoomTransitionEvent(*this->previousRoom, *target, side));
    }
  }

  if (!player.isDead() && !this->levelSwitching) {
    if (player.getBody()->getBounds().min.getY() >
        this->activeRoom->getBottom() + FALL_DEATH_MARGIN)
      player.die();

    this->enforcePlayerBounds(player);
  }

  this->activeRoom->update(dt, player);

  if (player.isDead())
    return;

  player.lastUpdate(dt);
}

void Level::present(float alpha) {
  Player &player = *this->player;

  player.present(alpha);
  this->activeRoom->present(alpha);
}

void Level::updateVisibility(const Vec2 &viewPosition, const Vec2 &viewSize) {
  const float viewLeft = viewPosition.getX();
  const float viewTop = viewPosition.getY();
  const float viewRight = viewLeft + viewSize.getX();
  const float viewBottom = viewTop + viewSize.getY();

  for (const auto &room : this->rooms) {
    if (!room)
      continue;

    const LevelAsset &asset = room->getAsset();
    const float left = static_cast<float>(asset.getX());
    const float top = static_cast<float>(asset.getY());
    const float right = left + static_cast<float>(asset.getWidth());
    const float bottom = top + static_cast<float>(asset.getHeight());

    const bool visible = !(right <= viewLeft || left >= viewRight ||
                           bottom <= viewTop || top >= viewBottom);
    room->setVisible(visible);
  }
}

bool Level::isSwitchingLevel() const { return this->levelSwitching; }

void Level::reloadCurrentRoom() {
  if (this->previousRoom != nullptr) {
    this->previousRoom->unloadEntities();
    this->previousRoom = nullptr;
  }

  if (this->activeRoom != nullptr)
    this->activeRoom->reload();
}

Player &Level::getPlayer() { return *this->player; }

Room &Level::getCurrentRoom() { return *this->activeRoom; }

const Room &Level::getCurrentRoom() const { return *this->activeRoom; }

} // namespace celeste::game
