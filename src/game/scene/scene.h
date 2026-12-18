#pragma once

#include "engine/core/camera.h"
#include "engine/render/paint.h"
#include "engine/scenes/scene.h"

#include "game/asset/texture_atlas.h"
#include "game/particle/particle_types.h"
#include "game/scene/backdrop_painter.h"
#include "game/scene/level_transition.h"

#include <memory>

class Map;

class GameScene : public Scene {
private:
  TextureAtlas textureAtlas;
  ParticleTypes particleTypes;

  Camera2D camera;
  BackdropPainter backdropPainter;

  std::unique_ptr<Map> map;
  std::unique_ptr<LevelTransition> levelTransition;

public:
  GameScene();
  ~GameScene() override;

  void open() override;

  void update(double dt) override;

  void present(const RenderFrame &frame) override;

  void render(Paint &paint) override;

  Map &getMap();
};
