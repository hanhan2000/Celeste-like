#pragma once

#include "engine/physics/physics.h"
#include "game/entity/player.h"

#include <memory>
#include <vector>

class AssetManager;
class Level;
class MapAsset;
class ParticleManager;
class ParticleTypes;
class Scene;
class TextureAtlas;

class Map {
private:
  Physics2D physics;

  Scene &scene;

  Player &player;

  std::vector<std::unique_ptr<Level>> levels;

  Level *activeLevel = nullptr;

  bool levelSwitching = false;
  float levelSwitchElapsed = 0.0f;

  BodyMode savedPlayerMode = BodyMode::DYNAMIC;
  bool savedPlayerGrounded = false;

public:
  Map(const MapAsset &mapAsset, Scene &scene, AssetManager &assetManager,
      TextureAtlas &textureAtlas, ParticleManager &particles,
      const ParticleTypes &particleTypes);

  ~Map();

  void update(float dt);

  void present(float alpha);

  void render(Paint &paint, const Vec2 &viewPosition, const Vec2 &viewSize);

  bool isSwitchingLevel() const;

  Player &getPlayer();

  Level &getCurrentLevel();
};
