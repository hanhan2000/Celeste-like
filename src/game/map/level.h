#pragma once

#include "engine/physics/physics_defs.h"
#include "game/map/map_layout.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::scene {
class Scene;
}

namespace celeste::core {
class Camera2D;
}

namespace celeste::game {

class Room;
class LevelAsset;
class MapAsset;
class Player;

class Level {
private:
  core::Camera2D &camera;

  Player *player = nullptr;

  MapLayout layout;

  std::vector<std::unique_ptr<Room>> rooms;

  Room *activeRoom = nullptr;
  Room *previousRoom = nullptr;

  bool levelSwitching = false;
  float levelSwitchElapsed = 0.0f;

  math::Vec2 transitionTargetFoot;
  math::Vec2 transitionTargetPosition;

  physics::BodyMode savedPlayerMode = physics::BodyMode::Dynamic;

  Room *findRoom(const LevelAsset &asset) const;

  void enforcePlayerBounds(Player &player);

  void syncPlayerLevelBounds();

public:
  Level(const MapAsset &mapAsset, scene::Scene &scene, core::Camera2D &camera,
        const std::string &startRoomName = {});

  ~Level();

  void update(float dt);

  void updateVisuals(float dt);

  void postPhysics(float dt);

  void present(float alpha);

  void updateVisibility(const math::Vec2 &viewPosition,
                        const math::Vec2 &viewSize);

  bool isSwitchingLevel() const;

  void reloadCurrentRoom();

  Player &getPlayer();

  Room &getCurrentRoom();

  const Room &getCurrentRoom() const;
};

} // namespace celeste::game
