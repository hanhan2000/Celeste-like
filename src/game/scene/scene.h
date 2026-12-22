#pragma once

#include "engine/core/camera.h"
#include "engine/event/event_manager.h"
#include "engine/input/input_router.h"
#include "engine/scene/scene.h"

#include "game/scene/backdrop_painter.h"

#include <memory>
#include <optional>
#include <random>
#include <string>

namespace celeste::scene {
class SceneContext;
}

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::game {

enum class PauseAction;

class CutsceneDirector;
class LevelStateRestorer;
class Level;
class ParticlePresets;
class ParticleListener;
class ParticleCanvasItem;
class ProgressTracker;
class SoundListener;
class StrawberryPulseListener;
class PlayerDeathEffectListener;
class PlayerDashTrailListener;
class PlayerDashScreenListener;
class PlayerDeathTransitionListener;
class PlayerTransitionListener;
class ScreenFade;

class GameScene : public scene::Scene {
private:
  core::Camera2D camera;
  BackdropPainter backdropBackground{false};
  BackdropPainter backdropForeground{true};

  std::unique_ptr<Level> level;

  std::string mapKey;

  std::mt19937 random{0};

  std::unique_ptr<ParticlePresets> particlePresets;
  std::unique_ptr<ParticleListener> particleListener;
  std::unique_ptr<ParticleCanvasItem> particleCanvasItem;
  std::unique_ptr<SoundListener> soundListener;
  std::unique_ptr<StrawberryPulseListener> strawberryPulseListener;
  std::unique_ptr<PlayerDeathEffectListener> playerDeathEffectListener;
  std::unique_ptr<PlayerDashTrailListener> playerDashTrailListener;
  std::unique_ptr<PlayerDashScreenListener> playerDashScreenListener;
  std::unique_ptr<PlayerDeathTransitionListener> playerDeathTransitionListener;
  std::unique_ptr<PlayerTransitionListener> playerTransitionListener;
  std::unique_ptr<effect::ScreenEffects> screenEffects;
  std::unique_ptr<ScreenFade> screenFade;
  std::unique_ptr<ProgressTracker> progress;
  std::unique_ptr<LevelStateRestorer> levelStateRestorer;
  std::unique_ptr<CutsceneDirector> cutsceneDirector;
  std::optional<input::InputRouter::Barrier> pauseBarrier;
  std::optional<math::Vec2> cameraOverride;
  std::string audioLevelName;
  bool leaving = false;
  bool pauseOpen = false;
  event::EventManager::Subscription respawnSubscription;

  void snapCameraToPlayer();
  void returnToOverworld();
  void openPauseMenu();
  void onPauseAction(PauseAction action);
  void retryLevel();
  void resetPlayerInput();
  void playUiSound(const char *path);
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
