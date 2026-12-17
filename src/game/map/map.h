#pragma once

#include "engine/physics/physics.h"
#include "game/entity/player.h"

#include <memory>
#include <vector>

class AssetManager;
class Level;
class LevelAsset;
class MapAsset;
class ParticleManager;
class ParticleTypes;
class TextureAtlas;

class Map {
private:
  enum class ExitSide { Left, Right, Up, Down };

  static constexpr float TRANSITION_TRIGGER_DEPTH = 2.0f;

  Physics2D physics;

  Player player;

  std::vector<std::unique_ptr<Level>> levels;

  Level *activeLevel = nullptr;

  bool transitioning = false;

  BodyMode savedPlayerMode = BodyMode::DYNAMIC;
  bool savedPlayerGrounded = false;

  static bool areAdjacent(const LevelAsset &a, const LevelAsset &b);

  void connectAdjacentLevels();
  void setActiveLevel(Level &level);
  Level *findAdjacentLevel(const LevelAsset &from, ExitSide side) const;
  static bool isInsideTarget(const LevelAsset &target, ExitSide side,
                             const Vec2 &center);
  bool tryBeginTransition();

public:
  Map(const MapAsset &mapAsset, AssetManager &assetManager,
      TextureAtlas &textureAtlas, ParticleManager &particles,
      const ParticleTypes &particleTypes);

  ~Map();

  void update(float dt);
  void render(Paint &paint, const Vec2 &viewPosition, const Vec2 &viewSize);

  void finishTransition();
  bool isTransitioning() const;

  Player &getPlayer();
  Level &getCurrentLevel();
};
