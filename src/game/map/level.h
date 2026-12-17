#pragma once

#include "engine/physics/terrian.h"
#include "engine/render/paint.h"
#include "game/asset/level_asset.h"
#include "game/entity/decorator/decorator.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/scene/level_painter.h"

#include <memory>
#include <vector>

class AssetManager;
class ParticleManager;
class ParticleTypes;
class Physics2D;
class Player;
class TextureAtlas;

class Level : public Terrian2D {
private:
  const LevelAsset &asset;

  AssetManager &assetManager;

  TextureAtlas &textureAtlas;

  ParticleManager &particles;
  const ParticleTypes &particleTypes;

  LevelPainter levelPainter;

  std::vector<const LevelAsset *> terrainNeighbors;

  std::vector<std::unique_ptr<Obstacle>> obstacles;
  std::vector<std::unique_ptr<Decorator>> decorators;

  bool active = false;

  void createObstacles();
  void createDecorators();

  bool isWorldCellSolid(int worldCol, int worldRow) const;

public:
  Level(const LevelAsset &asset, AssetManager &assetManager,
        TextureAtlas &textureAtlas, ParticleManager &particles,
        const ParticleTypes &particleTypes);

  void activate(Physics2D &physics);
  void deactivate(Physics2D &physics);

  void addTerrainNeighbor(const LevelAsset &neighbor);

  void update(float dt, Player &player);
  void render(Paint &paint);

  const LevelAsset &getAsset() const;

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  bool isSolidRect(float x, float y, float width, float height) const override;
};
