#pragma once

#include "engine/core/camera.h"
#include "engine/event/event_manager.h"
#include "engine/input/input_router.h"
#include "engine/scene/scene.h"

#include "game/scene/backdrop_painter.h"
#include "game/scene/level_transition.h"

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

namespace celeste::script {
class Script;
}

namespace celeste::game {

enum class PauseAction;

class CutsceneRunner;
class Map;
class ParticlePresets;
class ParticleListener;
class ParticleCanvasItem;
class SoundListener;
class PlayerDeathEffectListener;
class PlayerDashTrailListener;
class PlayerDashScreenListener;
class PlayerDeathTransitionListener;
class ScreenFade;

class GameScene : public scene::Scene {
private:
  core::Camera2D camera;
  BackdropPainter backdropBackground{false};
  BackdropPainter backdropForeground{true};

  std::unique_ptr<Map> map;
  std::unique_ptr<LevelTransition> levelTransition;

  std::string mapKey;

  std::mt19937 random{0};

  std::unique_ptr<ParticlePresets> particlePresets;
  std::unique_ptr<ParticleListener> particleListener;
  std::unique_ptr<ParticleCanvasItem> particleCanvasItem;
  std::unique_ptr<SoundListener> soundListener;
  std::unique_ptr<PlayerDeathEffectListener> playerDeathEffectListener;
  std::unique_ptr<PlayerDashTrailListener> playerDashTrailListener;
  std::unique_ptr<PlayerDashScreenListener> playerDashScreenListener;
  std::unique_ptr<PlayerDeathTransitionListener> playerDeathTransitionListener;
  std::unique_ptr<effect::ScreenEffects> screenEffects;
  std::unique_ptr<ScreenFade> screenFade;
  std::unique_ptr<CutsceneRunner> cutsceneRunner;
  std::optional<input::InputRouter::Barrier> pauseBarrier;
  std::optional<math::Vec2> cameraOverride;
  bool leaving = false;
  bool pauseOpen = false;
  event::EventManager::Subscription deathSubscription;
  event::EventManager::Subscription respawnSubscription;

  void snapCameraToPlayer();
  void updateSaveSession();
  void returnToOverworld();
  void openPauseMenu();
  void onPauseAction(PauseAction action);
  void retryLevel();
  void resetPlayerInput();
  void playUiSound(const char *path);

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

  bool playCutscene(std::unique_ptr<script::Script> script);
  void skipCutscene();
  bool isCutscenePlaying() const;

  void setBackgroundSnowAlpha(float alpha);
  void setForegroundSnowAlpha(float alpha);

  math::Vec2 getCameraPosition() const;
  void setCameraOverride(const math::Vec2 &position);
  void clearCameraOverride();
  void completeArea();

  Map &getMap();
};

} // namespace celeste::game
