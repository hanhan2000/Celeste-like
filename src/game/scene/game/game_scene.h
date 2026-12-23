#pragma once

#include "engine/event/event_manager.h"
#include "engine/math/vec.h"
#include "engine/scene/scene.h"

#include <memory>
#include <random>
#include <string>

namespace celeste::scene {
class SceneContext;
}

namespace celeste::game {

enum class PauseAction;

class CutsceneDirector;
class GamePresentation;
class LevelStateRestorer;
class Level;
class ParticlePresets;
class ParticleListener;
class PauseMenuController;
class ProgressTracker;
class SoundListener;
class PlayerDeathTransitionListener;
class PlayerTransitionListener;

class GameScene : public scene::Scene {
private:
  std::unique_ptr<GamePresentation> presentation;
  std::unique_ptr<Level> level;

  std::string mapKey;

  std::mt19937 random{0};

  std::unique_ptr<ParticlePresets> particlePresets;
  std::unique_ptr<ParticleListener> particleListener;
  std::unique_ptr<SoundListener> soundListener;
  std::unique_ptr<PlayerDeathTransitionListener> playerDeathTransitionListener;
  std::unique_ptr<PlayerTransitionListener> playerTransitionListener;
  std::unique_ptr<ProgressTracker> progress;
  std::unique_ptr<LevelStateRestorer> levelStateRestorer;
  std::unique_ptr<CutsceneDirector> cutsceneDirector;
  std::unique_ptr<PauseMenuController> pauseMenu;
  std::string audioLevelName;
  bool leaving = false;
  event::EventManager::Subscription respawnSubscription;

  void returnToOverworld();
  void openPauseMenu();
  void retryLevel();
  void resetPlayerInput();
  void updateChapterAudio();

public:
  GameScene();
  ~GameScene() override;

  bool onLoad(scene::SceneContext &context) override;

  void onEnter() override;

  void onExit() override;

  void onFixedUpdate(double dt) override;

  void onPostFixedUpdate(double dt) override;

  void onUpdate(const core::FrameInfo &frame) override;

  void present(const core::FrameInfo &frame) override;

  void setBackgroundSnowAlpha(float alpha);
  void setForegroundSnowAlpha(float alpha);

  math::Vec2 getCameraPosition() const;
  void setCameraOverride(const math::Vec2 &position);
  void clearCameraOverride();
  void completeArea();

  Level &getLevel();
};

} // namespace celeste::game
