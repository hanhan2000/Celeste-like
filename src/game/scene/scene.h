#pragma once

#include "engine/core/camera.h"
#include "engine/scene/scene.h"

#include "game/scene/backdrop_painter.h"
#include "game/scene/level_transition.h"

#include <memory>
#include <random>
#include <string>

namespace celeste::scene {
class SceneContext;
}

namespace celeste::game {

class Map;
class ParticlePresets;
class ParticleListener;
class ParticleCanvasItem;
class SoundListener;

class GameScene : public scene::Scene {
private:
  core::Camera2D camera;
  BackdropPainter backdropPainter;

  std::unique_ptr<Map> map;
  std::unique_ptr<LevelTransition> levelTransition;

  std::string mapKey;

  std::mt19937 random{0};

  std::unique_ptr<ParticlePresets> particlePresets;
  std::unique_ptr<ParticleListener> particleListener;
  std::unique_ptr<ParticleCanvasItem> particleCanvasItem;
  std::unique_ptr<SoundListener> soundListener;

  void updateSaveLocation();

public:
  GameScene();
  ~GameScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onUpdate(double dt) override;

  void postPhysics(double dt) override;

  void present(const core::FrameInfo &frame, render::RenderViews &views) override;

  Map &getMap();
};

} // namespace celeste::game
