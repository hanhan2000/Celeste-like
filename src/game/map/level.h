#pragma once

#include "engine/physics/body2d.h"
#include "game/asset/level_asset.h"
#include "game/entity/decorator/decorator.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/map/surface.h"
#include "game/scene/level_painter.h"

#include <vector>

class Player;
class Scene;

class Level {
private:
  const LevelAsset &asset;

  Scene &scene;

  LevelPainter levelPainter;

  std::vector<const LevelAsset *> terrainNeighbors;

  std::vector<Obstacle *> obstacles;
  std::vector<Decorator *> decorators;

  Body2D terrainBody;

  bool active = false;

public:
  Level(const LevelAsset &asset, Scene &scene);

  void activate();

  void deactivate();

  void addTerrainNeighbor(const LevelAsset &neighbor);

  void update(float dt, Player &player);

  void present(float alpha);

  void setVisible(bool visible);

  void setRenderOrder(int order);

  const LevelAsset &getAsset() const;

  Vec2 getCameraOffset() const;

  float getCameraBoundsHeight() const;

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  SurfaceType getSurfaceAt(const Vec2 &point) const;

  SurfaceType getStepSurface(const Vec2 &foot, float halfWidth) const;
};
