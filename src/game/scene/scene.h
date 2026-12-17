#pragma once

#include "engine/asset/asset.h"
#include "engine/core/camera.h"
#include "engine/particle/particle_manager.h"
#include "engine/physics/physics.h"
#include "engine/render/paint.h"
#include "engine/scenes/scene.h"

#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/decorator/lamp.h"
#include "game/entity/decorator/wire.h"
#include "game/entity/obstacle/obstacle.h"
#include "game/entity/player.h"
#include "game/particle/particle_types.h"
#include "game/scene/backdrop_painter.h"
#include "game/scene/level_painter.h"

#include <memory>
#include <vector>

class GameScene : public Scene {
private:
  AssetManager &assetMananger;

  Physics2D physics;

  Camera2D camera;

  ParticleTypes particleTypes;

  ParticleManager particles;

  Player player;

  std::vector<std::unique_ptr<Obstacle>> obstacles;

  std::vector<std::unique_ptr<Lamp>> lamps;

  std::vector<std::unique_ptr<Wire>> wires;

  MapAsset *map;
  int currentLevel = 1;

  TextureAtlas textureAtlas;
  LevelPainter levelPainter;
  BackdropPainter backdropPainter;

  void createObstacles(const Level &level);

  void createDecorations(const Level &level);

public:
  GameScene(AssetManager &assetMananger, MapAsset *map)
      : assetMananger(assetMananger), player(assetMananger), map(map) {}

  void open() override;

  void update(double dt) override;

  void render(Paint &paint) override;

  virtual void present(float alpha);

  Player *getPlayer() { return &this->player; }
};
