#pragma once

#include "engine/asset/asset.h"
#include "engine/core/camera.h"
#include "engine/particle/particle_manager.h"
#include "engine/render/paint.h"
#include "engine/scenes/scene.h"

#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/map/map.h"
#include "game/particle/particle_types.h"
#include "game/scene/backdrop_painter.h"

#include <memory>

class GameScene : public Scene {
private:
  static constexpr float CAMERA_TRANSITION_DURATION = 0.65f;

  AssetManager &assetMananger;

  TextureAtlas textureAtlas;

  ParticleTypes particleTypes;
  ParticleManager particles;

  Camera2D camera;

  BackdropPainter backdropPainter;

  MapAsset *mapAsset;
  std::unique_ptr<Map> map;

  void beginCameraTransition();

public:
  GameScene(AssetManager &assetMananger, MapAsset *map)
      : assetMananger(assetMananger), mapAsset(map) {}

  void open() override;

  void update(double dt) override;

  void render(Paint &paint, float frameDelta) override;

  Map &getMap();
};
