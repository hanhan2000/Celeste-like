#include "game/scene/game/game_presentation.h"

#include "engine/asset/asset_scope.h"
#include "engine/effect/screen_effects.h"
#include "engine/event/event_manager.h"
#include "engine/particle/particle_manager.h"
#include "engine/render/camera_shake.h"
#include "engine/render/view_raster.h"
#include "engine/scene/scene.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/effect/player_dash_screen.h"
#include "game/effect/player_dash_trail.h"
#include "game/effect/player_death_effect.h"
#include "game/effect/screen_fade.h"
#include "game/effect/strawberry_pulse.h"
#include "game/entity/player/player.h"
#include "game/listener/player_dash_screen_listener.h"
#include "game/listener/player_dash_trail_listener.h"
#include "game/listener/player_death_effect_listener.h"
#include "game/listener/strawberry_pulse_listener.h"
#include "game/map/level.h"
#include "game/map/room.h"
#include "game/scene/game/backdrop_context.h"
#include "game/render/camera_zoom.h"
#include "game/render/lighting/bloom_source.h"
#include "game/render/lighting/light_source.h"
#include "game/render/lighting/lighting_data.h"
#include "game/render/render_layer.h"
#include "game/scene/game/particle_canvas_item.h"

#include <cstdio>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::event;
using namespace celeste::particle;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr float ENTER_FADE_SECONDS = 0.3f;
constexpr float BASE_LIGHTING_ALPHA = 0.05f;
constexpr float DARK_ROOM_ALPHA = 0.75f;

} // namespace

GamePresentation::GamePresentation(Scene &scene) : scene(scene) {}

GamePresentation::~GamePresentation() = default;

bool GamePresentation::load(const MapAsset &map, Level &level,
                            const TextureAtlas &atlas,
                            const TextureAtlas *miscAtlas) {
  ParticleManager *particles = this->scene.getService<ParticleManager>();
  EventManager *events = this->scene.getService<EventManager>();
  if (particles == nullptr || events == nullptr)
    return false;

  if (!this->backdropBackground.load(map.getStyleBackgrounds(),
                                     map.getStyleForegrounds(), atlas,
                                     miscAtlas) ||
      !this->backdropForeground.load(map.getStyleBackgrounds(),
                                     map.getStyleForegrounds(), atlas,
                                     miscAtlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->backdropBackground.setOrder(0);
  this->backdropBackground.attach(
      this->scene
          .getRenderLayer(static_cast<int>(GameRenderLayer::Background))
          .getCanvasSpace());
  this->backdropForeground.setOrder(1);
  this->backdropForeground.attach(
      this->scene
          .getRenderLayer(static_cast<int>(GameRenderLayer::Foreground))
          .getCanvasSpace());

  this->particleCanvasItem = std::make_unique<ParticleCanvasItem>(*particles);
  this->particleCanvasItem->setOrder(1);
  this->particleCanvasItem->attach(this->scene.getCanvasSpace());

  Player &player = level.getPlayer();

  this->playerDeathEffect = std::make_unique<PlayerDeathEffect>(
      this->scene.getAssets(), this->scene.getCanvasSpace(),
      player.getOrder() + 1);
  this->playerDeathEffectListener =
      std::make_unique<PlayerDeathEffectListener>(*this->playerDeathEffect);
  this->playerDeathEffectListener->subscribe(*events);

  this->playerDashTrail = std::make_unique<PlayerDashTrail>(
      player, this->scene.getCanvasSpace(), player.getOrder() - 1);
  this->playerDashTrailListener =
      std::make_unique<PlayerDashTrailListener>(*this->playerDashTrail);
  this->playerDashTrailListener->subscribe(*events);

  CameraShake *cameraShake = nullptr;
  if (!this->scene.getViews().empty())
    cameraShake =
        this->scene.getViews().front().cameraEffects.get<CameraShake>();
  if (cameraShake != nullptr) {
    this->playerDashScreen =
        std::make_unique<PlayerDashScreen>(*cameraShake);
    this->playerDashScreenListener =
        std::make_unique<PlayerDashScreenListener>(player,
                                                   *this->playerDashScreen);
    this->playerDashScreenListener->subscribe(*events);
  }

  this->screenEffects = std::make_unique<effect::ScreenEffects>(
      this->scene.getUiLayer().getCanvasSpace());
  this->strawberryPulse = std::make_unique<StrawberryPulse>();
  this->strawberryPulseListener =
      std::make_unique<StrawberryPulseListener>(*this->strawberryPulse);
  this->strawberryPulseListener->subscribe(*events);
  this->screenFade =
      std::make_unique<ScreenFade>(this->scene.getUiLayer().getCanvasSpace());
  return true;
}

void GamePresentation::enter() {
  if (this->screenFade == nullptr)
    return;

  this->screenFade->snapTo(1.0f);
  this->screenFade->fadeTo(0.0f, ENTER_FADE_SECONDS);
}

void GamePresentation::update(float dt, Level &level,
                              const std::set<std::string> &sessionFlags) {
  if (this->playerDashTrail != nullptr)
    this->playerDashTrail->update(dt);

  if (this->playerDashScreen != nullptr)
    this->playerDashScreen->update(dt);
  if (this->strawberryPulse != nullptr)
    this->strawberryPulse->update(dt);

  if (this->cameraOverride.has_value()) {
    this->camera.setPosition(*this->cameraOverride);
  } else {
    this->camera.update(dt, level.getPlayer().getCameraFocus(),
                        level.getCurrentRoom().getCameraOffset());
  }

  const BackdropContext backdropContext{
      .levelName = level.getCurrentRoom().getAsset().getName(),
      .flags = &sessionFlags,
      .transitioning = level.isSwitchingLevel(),
      .dreaming = false,
      .cameraX = this->camera.getPosition().getX(),
  };
  this->backdropBackground.update(dt, backdropContext);
  this->backdropForeground.update(dt, backdropContext);

  if (this->playerDeathEffect != nullptr)
    this->playerDeathEffect->update(dt);

  if (this->screenEffects != nullptr)
    this->screenEffects->update(dt);
}

void GamePresentation::updateVisuals(float dt, Level &level) {
  if (this->screenFade != nullptr)
    this->screenFade->update(dt);

  level.updateVisuals(dt);
}

void GamePresentation::present(const FrameInfo &frame, Level &level,
                               ParticleManager &particles) {
  level.present(frame.interpolationAlpha);
  particles.present(frame.interpolationAlpha);

  WorldView &view = this->scene.getViews().front();
  const math::Vec2 renderCamera =
      this->camera.getRenderPosition(frame.interpolationAlpha);
  view.view2D.position = renderCamera;
  view.view2D.size = this->camera.getViewSize();

  ViewLayer *gameplayLayer = nullptr;
  for (RenderGroup &group : view.groups) {
    if (gameplayLayer != nullptr)
      break;

    for (ViewLayer &layer : group.layers) {
      if (layer.renderLayer != static_cast<int>(GameRenderLayer::Gameplay))
        continue;

      gameplayLayer = &layer;
      break;
    }
  }
  if (gameplayLayer != nullptr) {
    if (this->playerDashScreen != nullptr)
      this->playerDashScreen->fillBursts(
          gameplayLayer->postProcess.distortionBursts);
    if (this->strawberryPulse != nullptr)
      this->strawberryPulse->appendBursts(
          gameplayLayer->postProcess.distortionBursts);
  }

  CameraZoom *zoom = this->scene.getService<CameraZoom>();
  if (zoom != nullptr) {
    zoom->update(frame.simulationDelta);
    view.zoom.scale = zoom->getZoom();
    view.zoom.targetScale = zoom->getTargetZoom();
    view.zoom.focus = zoom->getFocus();
  }

  if (view.groups.empty())
    return;

  const ViewRaster raster =
      resolveViewRaster(view, view.groups.front(), view.view2D);
  level.updateVisibility(raster.extractionView.position,
                         raster.extractionView.size);

  std::vector<LightSource> lights;
  for (LightEmitter *emitter : this->scene.getEntities<LightEmitter>()) {
    LightSource light;
    if (emitter->getLight(light))
      lights.push_back(light);
  }

  std::vector<BloomSource> blooms;
  for (BloomEmitter *emitter : this->scene.getEntities<BloomEmitter>()) {
    BloomSource bloom;
    if (emitter->getBloom(bloom))
      blooms.push_back(bloom);
  }

  auto lighting = std::make_shared<LightingData>();
  lighting->darkness =
      level.getCurrentRoom().getAsset().isDark() ? DARK_ROOM_ALPHA
                                                 : BASE_LIGHTING_ALPHA;
  lighting->lights = std::move(lights);
  lighting->blooms = std::move(blooms);

  for (ViewLayer &layer : view.groups.front().layers) {
    if (layer.renderLayer != static_cast<int>(GameRenderLayer::Gameplay))
      continue;
    layer.data = std::move(lighting);
    break;
  }
}

bool GamePresentation::fadeTo(float alpha, float seconds,
                               std::function<void()> onComplete) {
  if (this->screenFade == nullptr)
    return false;

  this->screenFade->fadeTo(alpha, seconds, std::move(onComplete));
  return true;
}

Camera2D &GamePresentation::getCamera() { return this->camera; }

math::Vec2 GamePresentation::getCameraPosition() const {
  return this->camera.getPosition();
}

void GamePresentation::setCameraOverride(const math::Vec2 &position) {
  this->cameraOverride = position;
  this->camera.setPosition(position);
}

void GamePresentation::clearCameraOverride() { this->cameraOverride.reset(); }

void GamePresentation::setBackgroundSnowAlpha(float alpha) {
  this->backdropBackground.setSnowAlpha(alpha);
}

void GamePresentation::setForegroundSnowAlpha(float alpha) {
  this->backdropForeground.setSnowAlpha(alpha);
}

void GamePresentation::snapCameraToPlayer(Level &level) {
  const Room &room = level.getCurrentRoom();
  const LevelAsset &asset = room.getAsset();

  this->camera.setBounds(
      static_cast<float>(asset.getX()), static_cast<float>(asset.getY()),
      static_cast<float>(asset.getWidth()), room.getCameraBoundsHeight());
  this->camera.snapTo(level.getPlayer().getFoot(), room.getCameraOffset());
}

effect::ScreenEffects &GamePresentation::getScreenEffects() {
  return *this->screenEffects;
}

} // namespace celeste::game
