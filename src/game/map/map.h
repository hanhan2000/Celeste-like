#pragma once

#include "engine/physics/physics_defs.h"

#include <memory>
#include <string>
#include <vector>

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class Level;
class MapAsset;
class Player;

class Map {
private:
  Player *player = nullptr;

  std::vector<std::unique_ptr<Level>> levels;

  Level *activeLevel = nullptr;
  Level *previousLevel = nullptr;

  bool levelSwitching = false;
  float levelSwitchElapsed = 0.0f;

  physics::BodyMode savedPlayerMode = physics::BodyMode::Dynamic;

  void enforcePlayerBounds(Player &player);

  void syncPlayerLevelBounds();

public:
  Map(const MapAsset &mapAsset, scene::Scene &scene,
      const std::string &startLevel = {});

  ~Map();

  void update(float dt);

  void updateVisuals(float dt);

  void postPhysics(float dt);

  void present(float alpha);

  void updateVisibility(const math::Vec2 &viewPosition,
                        const math::Vec2 &viewSize);

  bool isSwitchingLevel() const;

  void reloadCurrentLevel();

  Player &getPlayer();

  Level &getCurrentLevel();

  const Level &getCurrentLevel() const;
};

} // namespace celeste::game
