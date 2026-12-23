#pragma once

#include "engine/core/camera.h"
#include "engine/core/frame_info.h"
#include "game/scene/game/backdrop_painter.h"

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>

namespace celeste::effect {
class ScreenEffects;
}

namespace celeste::particle {
class ParticleManager;
}

namespace celeste::scene {
class Scene;
}

namespace celeste::game {

class Level;
class MapAsset;
class ParticleCanvasItem;
class PlayerDashScreen;
class PlayerDashScreenListener;
class PlayerDashTrail;
class PlayerDashTrailListener;
class PlayerDeathEffect;
class PlayerDeathEffectListener;
class ScreenFade;
class StrawberryPulse;
class StrawberryPulseListener;
class TextureAtlas;

// GameScene 的表现层：相机、背景、粒子绘制、屏幕效果与纯表现型事件监听。
class GamePresentation {
private:
  scene::Scene &scene;

  core::Camera2D camera;
  BackdropPainter backdropBackground{false};
  BackdropPainter backdropForeground{true};

  std::unique_ptr<ParticleCanvasItem> particleCanvasItem;
  std::unique_ptr<effect::ScreenEffects> screenEffects;
  std::unique_ptr<ScreenFade> screenFade;
  std::unique_ptr<PlayerDashTrail> playerDashTrail;
  std::unique_ptr<PlayerDashScreen> playerDashScreen;
  std::unique_ptr<PlayerDeathEffect> playerDeathEffect;
  std::unique_ptr<StrawberryPulse> strawberryPulse;
  std::unique_ptr<StrawberryPulseListener> strawberryPulseListener;
  std::unique_ptr<PlayerDeathEffectListener> playerDeathEffectListener;
  std::unique_ptr<PlayerDashTrailListener> playerDashTrailListener;
  std::unique_ptr<PlayerDashScreenListener> playerDashScreenListener;
  std::optional<math::Vec2> cameraOverride;

public:
  explicit GamePresentation(scene::Scene &scene);
  ~GamePresentation();

  GamePresentation(const GamePresentation &) = delete;
  GamePresentation &operator=(const GamePresentation &) = delete;

  bool load(const MapAsset &map, Level &level, const TextureAtlas &atlas,
            const TextureAtlas *miscAtlas);

  void enter();

  void update(float dt, Level &level, const std::set<std::string> &sessionFlags);

  void updateVisuals(float dt, Level &level);

  void present(const core::FrameInfo &frame, Level &level,
               particle::ParticleManager &particles);

  bool fadeTo(float alpha, float seconds,
              std::function<void()> onComplete = {});

  core::Camera2D &getCamera();

  math::Vec2 getCameraPosition() const;
  void setCameraOverride(const math::Vec2 &position);
  void clearCameraOverride();

  void setBackgroundSnowAlpha(float alpha);
  void setForegroundSnowAlpha(float alpha);

  void snapCameraToPlayer(Level &level);

  effect::ScreenEffects &getScreenEffects();
};

} // namespace celeste::game
