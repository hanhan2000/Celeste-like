#pragma once

#include "engine/physics/body2d.h"
#include "game/entity/player.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class Level;
class MapAsset;

class Map {
private:
  scene::Scene &scene;

  Player &player;

  std::vector<std::unique_ptr<Level>> levels;

  Level *activeLevel = nullptr;

  bool levelSwitching = false;
  float levelSwitchElapsed = 0.0f;

  physics::BodyMode savedPlayerMode = physics::BodyMode::Dynamic;

public:
  Map(const MapAsset &mapAsset, scene::Scene &scene,
      const std::string &startLevel = {});

  ~Map();

  void update(float dt);

  void postPhysics(float dt);

  void present(float alpha);

  void updateVisibility(const math::Vec2 &viewPosition, const math::Vec2 &viewSize);

  bool isSwitchingLevel() const;

  Player &getPlayer();

  Level &getCurrentLevel();

  const Level &getCurrentLevel() const;
};

} // namespace celeste::game
