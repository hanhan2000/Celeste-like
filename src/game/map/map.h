#pragma once

#include "engine/physics/body2d.h"
#include "game/entity/player.h"

#include <memory>
#include <vector>

class Level;
class MapAsset;
class Scene;

class Map {
private:
  Scene &scene;

  Player &player;

  std::vector<std::unique_ptr<Level>> levels;

  Level *activeLevel = nullptr;

  bool levelSwitching = false;
  float levelSwitchElapsed = 0.0f;

  BodyMode savedPlayerMode = BodyMode::Dynamic;
  bool savedPlayerGrounded = false;

public:
  Map(const MapAsset &mapAsset, Scene &scene);

  ~Map();

  void update(float dt);

  void postPhysics(float dt);

  void present(float alpha);

  void updateVisibility(const Vec2 &viewPosition, const Vec2 &viewSize);

  bool isSwitchingLevel() const;

  Player &getPlayer();

  Level &getCurrentLevel();

  const Level &getCurrentLevel() const;
};
