#pragma once

#include "engine/physics/body2d.h"
#include "game/asset/level_asset.h"
#include "game/entity/decorator/decorator.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/map/surface.h"
#include "game/scene/level_painter.h"

#include <vector>

namespace celeste::scene {
class Scene;
}

namespace celeste::render {
class CanvasItem;
}

namespace celeste::game {

class Player;
class Car;
class NPC00Granny;

class Level {
private:
  const LevelAsset &asset;

  scene::Scene &scene;

  LevelPainter levelPainter;

  std::vector<const LevelAsset *> terrainNeighbors;

  std::vector<Obstacle *> obstacles;
  std::vector<Decorator *> decorators;
  std::vector<Car *> cars;
  std::vector<NPC00Granny *> npcs;

  physics::Body2D terrainBody;

  math::Vec2 respawnPoint;

  bool active = false;

  void applyClipRect(render::CanvasItem &item);

public:
  Level(const LevelAsset &asset, scene::Scene &scene, Player &player);

  void activate();

  void deactivate();

  void addTerrainNeighbor(const LevelAsset &neighbor);

  void addDecorator(Decorator &decorator);

  void update(float dt, Player &player);

  void present(float alpha);

  void setVisible(bool visible);

  void setRenderOrder(int order);

  const LevelAsset &getAsset() const;

  math::Vec2 getSpawnPoint(const math::Vec2 &from) const;
  void updateRespawnPoint(const math::Vec2 &from);
  const math::Vec2 &getRespawnPoint() const { return this->respawnPoint; }

  float getBottom() const;

  math::Vec2 getCameraOffset() const;

  float getCameraBoundsHeight() const;

  bool isSolid(int col, int row) const;

  bool isSolidAt(int worldX, int worldY) const;

  SurfaceType getSurfaceAt(const math::Vec2 &point) const;

  SurfaceType getStepSurface(const math::Vec2 &foot, float halfWidth) const;
};

} // namespace celeste::game
