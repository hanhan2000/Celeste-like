#pragma once

#include "engine/physics/terrian.h"
#include "engine/render/paint.h"
#include "game/asset/level_asset.h"
#include "game/entity/decorator/decorator.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/scene/level_painter.h"

#include <vector>

class Player;
class Scene;

class Level : public Terrian2D {
private:
  const LevelAsset &asset;

  Scene &scene;

  LevelPainter levelPainter;

  std::vector<const LevelAsset *> terrainNeighbors;

  std::vector<Obstacle *> obstacles;
  std::vector<Decorator *> decorators;

  bool active = false;

public:
  Level(const LevelAsset &asset, Scene &scene);

  void activate();

  void deactivate();

  void addTerrainNeighbor(const LevelAsset &neighbor);

  void update(float dt, Player &player);

  void present(float alpha);

  void render(Paint &paint);

  const LevelAsset &getAsset() const;

  Vec2 getCameraOffset() const;

  float getCameraBoundsHeight() const;

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  bool isSolidRect(float x, float y, float width, float height) const override;
};
