#pragma once

#include "engine/core/camera.h"
#include "engine/render/paint.h"
#include "engine/scenes/scene.h"

#include "game/scene/backdrop_painter.h"
#include "game/scene/level_transition.h"

#include <memory>
#include <random>

class Map;
class ParticleListener;

class GameScene : public Scene {
private:
  Camera2D camera;
  BackdropPainter backdropPainter;

  std::unique_ptr<Map> map;
  std::unique_ptr<LevelTransition> levelTransition;

  std::mt19937 random{0};

  std::unique_ptr<ParticleListener> particleListener;

public:
  GameScene();
  ~GameScene() override;

  ViewportConfig getViewportConfig() const override;

  void open() override;

  void update(double dt) override;

  void present(const RenderFrame &frame) override;

  void render(Paint &paint) override;

  Map &getMap();
};
