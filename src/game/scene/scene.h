#pragma once

#include "engine/core/camera.h"
#include "engine/scenes/scene.h"

#include "game/scene/backdrop_painter.h"
#include "game/scene/level_transition.h"

#include <memory>
#include <random>

class Map;
class ParticlePresets;
class ParticleListener;
class ParticleCanvasItem;
class SceneContext;
class SoundListener;

class GameScene : public Scene {
private:
  Camera2D camera;
  BackdropPainter backdropPainter;

  std::unique_ptr<Map> map;
  std::unique_ptr<LevelTransition> levelTransition;

  std::mt19937 random{0};

  std::unique_ptr<ParticlePresets> particlePresets;
  std::unique_ptr<ParticleListener> particleListener;
  std::unique_ptr<ParticleCanvasItem> particleCanvasItem;
  std::unique_ptr<SoundListener> soundListener;

public:
  GameScene();
  ~GameScene() override;

  ViewportConfig getViewportConfig() const override;

  RenderPipelineType getRenderPipelineType() const override {
    return RenderPipelineType::Canvas2D;
  }

  bool onLoad(SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void update(double dt) override;

  void postPhysics(double dt) override;

  void present(const RenderFrame &frame) override;

  Map &getMap();
};
