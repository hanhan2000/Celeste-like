#include "game/scene/scene.h"

#include "engine/asset/asset.h"
#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/core/time.h"
#include "engine/effect/screen_effects.h"
#include "engine/event/event_manager.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/particle/particle_manager.h"
#include "engine/render/camera_shake.h"
#include "engine/render/view_raster.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_manager.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/audio_director.h"
#include "game/audio/audio_tracks.h"
#include "game/cutscene/cutscene_director.h"
#include "game/dialogue/dialogue.h"
#include "game/effect/backdrop_context.h"
#include "game/effect/screen_fade.h"
#include "game/entity/player.h"
#include "game/event/player_respawn.h"
#include "game/listener/particle_listener.h"
#include "game/listener/player_dash_screen_listener.h"
#include "game/listener/player_dash_trail_listener.h"
#include "game/listener/player_death_effect_listener.h"
#include "game/listener/player_death_transition_listener.h"
#include "game/listener/player_transition_listener.h"
#include "game/listener/sound_listener.h"
#include "game/listener/strawberry_pulse_listener.h"
#include "game/map/room.h"
#include "game/map/level.h"
#include "game/map/map_service.h"
#include "game/overworld/overworld_scene.h"
#include "game/particle/particle_presets.h"
#include "game/render/camera_zoom.h"
#include "game/render/game_renderers.h"
#include "game/render/lighting/bloom_source.h"
#include "game/render/lighting/light_source.h"
#include "game/render/lighting/lighting_data.h"
#include "game/render/render_layer.h"
#include "game/save/save_manager.h"
#include "game/scene/particle_canvas_item.h"
#include "game/scene/pause_menu_layer.h"
#include "game/scene/ui_config.h"
#include "game/session/level_state_restorer.h"
#include "game/session/progress_tracker.h"

#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::audio;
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

GameScene::GameScene() : Scene(makeUiViewport()) {
  this->addService<EventManager>();
  this->addService<ParticleManager>();
  this->addService<Dialogue>(*this);
  this->addService<CameraZoom>();
}

GameScene::~GameScene() {
  // 先停进度监听，再清理过场，避免强制结束过场时的 onEnd 事件影响存档
  this->progress.reset();
  this->levelStateRestorer.reset();
  this->cutsceneDirector.reset();
  this->respawnSubscription = {};
  this->playerDeathTransitionListener.reset();
  this->playerTransitionListener.reset();
  this->screenEffects.reset();
  this->screenFade.reset();
  this->playerDeathEffectListener.reset();
  this->playerDashTrailListener.reset();
  this->playerDashScreenListener.reset();
  this->strawberryPulseListener.reset();
  this->level.reset();
  this->clearEntities();
}

bool GameScene::onLoad(SceneContext &context) {
  AssetManager *assets = this->getService<AssetManager>();
  ParticleManager *particles = this->getService<ParticleManager>();
  EventManager *events = this->getService<EventManager>();
  AudioManager *audio = this->getService<AudioManager>();

  if (assets == nullptr || particles == nullptr || events == nullptr ||
      audio == nullptr)
    return false;

  const int gameplayLayer = this->addRenderLayer();
  this->setDefaultRenderLayer(gameplayLayer);
  this->addRenderLayer();

  render::WorldView view;
  view.world = &this->getRenderWorld();
  view.viewport = render::ViewportConfig{
      .width = 320,
      .height = 180,
      .pixelSnap = true,
      .fit = render::ViewportConfig::Fit::CONTINUOUS,
      .filter = render::ViewportConfig::Filter::NEAREST,
  };
  view.view2D = render::View2D{{0.0f, 0.0f}, {320.0f, 180.0f}};

  render::RenderGroup gameplay;
  gameplay.presentation.renderMode = render::ViewRenderMode::LOGICAL;
  gameplay.presentation.pixelSnap = true;
  gameplay.presentation.filter = render::ViewportConfig::Filter::NEAREST;
  gameplay.presentation.subpixelPresent = true;
  if (GameRenderers *renderers = this->getService<GameRenderers>();
      renderers != nullptr)
    gameplay.renderer = renderers->world;

  for (int layerIndex = static_cast<int>(GameRenderLayer::Background);
       layerIndex <= static_cast<int>(GameRenderLayer::Foreground);
       ++layerIndex) {
    render::ViewLayer layer;
    layer.source = render::ViewLayerSource::Canvas;
    layer.renderLayer = layerIndex;
    gameplay.layers.push_back(std::move(layer));
  }
  view.groups.push_back(std::move(gameplay));

  render::WorldView &addedView = this->addView(std::move(view));
  addedView.cameraEffects.add<render::CameraShake>();

  SaveManager *saves = this->getService<SaveManager>();
  MapService *mapService = this->getService<MapService>();
  if (mapService == nullptr)
    return false;

  this->progress =
      std::make_unique<ProgressTracker>(saves, *events, mapService);
  this->levelStateRestorer =
      std::make_unique<LevelStateRestorer>(saves, *events);
  const ProgressTracker::StartPoint start = this->progress->beginSession();
  this->mapKey = start.mapKey;
  const std::string startLevel =
      start.startLevel.empty() ? mapService->getStartLevel(this->mapKey)
                               : start.startLevel;

  TextureAtlas *atlas =
      context.getAssets().load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return false;
  TextureAtlas *miscAtlas =
      context.getAssets().load<TextureAtlas>("atlases/Misc/index.json");

  this->particlePresets = std::make_unique<ParticlePresets>();
  if (!this->particlePresets->load(*atlas))
    return false;

  particles->clear();

  this->particleListener = std::make_unique<ParticleListener>(
      *particles, *this->particlePresets, this->random);
  this->particleListener->subscribe(*events);

  const MapAsset *mapAsset = mapService->loadMap(this->mapKey);
  if (mapAsset == nullptr)
    return false;

  if (!this->backdropBackground.load(mapAsset->getStyleBackgrounds(),
                                     mapAsset->getStyleForegrounds(), *atlas,
                                     miscAtlas) ||
      !this->backdropForeground.load(mapAsset->getStyleBackgrounds(),
                                     mapAsset->getStyleForegrounds(), *atlas,
                                     miscAtlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->backdropBackground.setOrder(0);
  this->backdropBackground.attach(
      this->getRenderLayer(static_cast<int>(GameRenderLayer::Background))
          .getCanvasSpace());
  this->backdropForeground.setOrder(1);
  this->backdropForeground.attach(
      this->getRenderLayer(static_cast<int>(GameRenderLayer::Foreground))
          .getCanvasSpace());

  this->particleCanvasItem = std::make_unique<ParticleCanvasItem>(*particles);
  this->particleCanvasItem->setOrder(1);
  this->particleCanvasItem->attach(this->getCanvasSpace());

  Dialogue *dialogue = this->getService<Dialogue>();
  CameraZoom *cameraZoom = this->getService<CameraZoom>();
  Time *time = this->getService<Time>();
  if (dialogue == nullptr || cameraZoom == nullptr || time == nullptr)
    return false;

  this->cutsceneDirector = std::make_unique<CutsceneDirector>(
      *this, *dialogue, *cameraZoom, *time, context.getInputRouter(), *events);

  this->level =
      std::make_unique<Level>(*mapAsset, *this, this->camera, startLevel);

  this->soundListener = std::make_unique<SoundListener>(
      *audio, *assets, *this->level, this->random);
  this->soundListener->subscribe(*events);

  this->playerDeathEffectListener = std::make_unique<PlayerDeathEffectListener>(
      context.getAssets(), this->getCanvasSpace(),
      this->level->getPlayer().getOrder() + 1);
  this->playerDeathEffectListener->subscribe(*events);

  this->playerDashTrailListener = std::make_unique<PlayerDashTrailListener>(
      this->level->getPlayer(), this->getCanvasSpace(),
      this->level->getPlayer().getOrder() - 1);
  this->playerDashTrailListener->subscribe(*events);

  render::CameraShake *cameraShake =
      this->getViews().front().cameraEffects.get<render::CameraShake>();
  if (cameraShake != nullptr) {
    this->playerDashScreenListener = std::make_unique<PlayerDashScreenListener>(
        this->level->getPlayer(), *cameraShake);
    this->playerDashScreenListener->subscribe(*events);
  }

  this->screenEffects = std::make_unique<effect::ScreenEffects>(
      this->getUiLayer().getCanvasSpace());
  this->strawberryPulseListener = std::make_unique<StrawberryPulseListener>();
  this->strawberryPulseListener->subscribe(*events);
  this->screenFade =
      std::make_unique<ScreenFade>(this->getUiLayer().getCanvasSpace());

  this->playerDeathTransitionListener =
      std::make_unique<PlayerDeathTransitionListener>(
          context.getAssets(), *this->screenEffects, context.getInputRouter(),
          *this->level);
  this->playerDeathTransitionListener->subscribe(*events);

  this->playerTransitionListener =
      std::make_unique<PlayerTransitionListener>(this->level->getPlayer());
  this->playerTransitionListener->subscribe(*events);

  this->respawnSubscription = events->subscribe<PlayerRespawnEvent>(
      [this](const PlayerRespawnEvent &) { this->snapCameraToPlayer(); });
  const render::WorldView &mainView = this->getViews().front();
  this->camera.setViewSize(mainView.view2D.size.getX(),
                           mainView.view2D.size.getY());
  this->snapCameraToPlayer();

  this->level->getPlayer().bind(context.getInput());

  input::Action pause;
  pause.set(input::ActionType::PRESS, [this] { this->openPauseMenu(); });
  context.getInput().getMapping().bind(input::KeyCode::KEY_ESCAPE, pause);
  return true;
}

void GameScene::onEnter() {
  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr) {
    if (this->mapKey == "1-ForsakenCity") {
      audio->setAmbience(AMBIENCE_CHAPTER1, AMBIENCE_VOLUME);
      this->audioLevelName.clear();
      this->updateChapterAudio();
    } else {
      audio->setMusic(MUSIC_PROLOGUE, MUSIC_VOLUME);
      audio->setAmbience(AMBIENCE_PROLOGUE, AMBIENCE_VOLUME);
    }
  }

  if (this->screenFade == nullptr)
    return;

  this->screenFade->snapTo(1.0f);
  this->screenFade->fadeTo(0.0f, ENTER_FADE_SECONDS);
}

void GameScene::onExit() {
  this->getContext().getSceneManager().setPaused(false);

  Time *time = this->getService<Time>();
  if (time != nullptr)
    time->setTimeScale(1.0f);

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr)
    audio->setPauseEffects(false);

  if (audio != nullptr && this->mapKey == "1-ForsakenCity") {
    audio->stopMusic(0.4f);
    audio->stopAmbience(0.4f);
  }

  if (this->progress != nullptr)
    this->progress->saveOnExit();
}

void GameScene::returnToOverworld() {
  if (this->leaving || this->screenFade == nullptr)
    return;

  this->leaving = true;
  this->screenFade->fadeTo(1.0f, 0.3f, [this] {
    if (this->progress != nullptr)
      this->progress->leaveArea();

    SceneManager &scenes = this->getContext().getSceneManager();
    if (!scenes.requestChange(
            [] { return std::make_unique<OverworldScene>(); })) {
      this->leaving = false;
      if (this->screenFade != nullptr)
        this->screenFade->fadeTo(0.0f, 0.3f);
    }
  });
}

void GameScene::openPauseMenu() {
  if (this->pauseOpen || this->leaving ||
      (this->cutsceneDirector != nullptr &&
       this->cutsceneDirector->isPlaying()))
    return;

  const bool pushed = this->getLayers().push([this] {
    return std::make_unique<PauseMenuLayer>(
        [this](PauseAction action) { this->onPauseAction(action); },
        [this](const char *path) { this->playUiSound(path); });
  });
  if (!pushed)
    return;

  this->pauseBarrier.emplace(this->getContext().getInputRouter().barrier());
  this->pauseOpen = true;
  this->resetPlayerInput();
  this->getContext().getSceneManager().setPaused(true);

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr)
    audio->setPauseEffects(true);
}

void GameScene::onPauseAction(PauseAction action) {
  this->pauseOpen = false;
  this->pauseBarrier.reset();

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr)
    audio->setPauseEffects(false);

  this->getContext().getSceneManager().setPaused(false);

  switch (action) {
  case PauseAction::Retry:
    this->retryLevel();
    break;
  case PauseAction::ReturnToMap:
    this->returnToOverworld();
    break;
  case PauseAction::Resume:
    break;
  }
}

void GameScene::retryLevel() {
  SceneManager &scenes = this->getContext().getSceneManager();
  if (!scenes.requestChange([] { return std::make_unique<GameScene>(); }))
    std::fprintf(stderr, "重新加载关卡失败\n");
}

void GameScene::resetPlayerInput() {
  if (this->level == nullptr)
    return;

  PlayerInput &input = this->level->getPlayer().getInput();
  input.setLeft(false);
  input.setRight(false);
  input.setUp(false);
  input.setDown(false);
  input.setGrab(false);
  input.setJump(false);
  input.setJumpPressed(false);
  input.setDashPressed(false);
}

void GameScene::playUiSound(const char *path) {
  if (path == nullptr)
    return;

  AudioManager *audio = this->getService<AudioManager>();
  if (audio == nullptr)
    return;

  AudioClip *clip = this->getAssets().load<AudioClip>(path);
  if (clip != nullptr)
    audio->play(*clip, AudioPlayOptions{
                           .volume = 1.0f,
                           .group = AudioGroup::Ui,
                       });
}

void GameScene::onFixedUpdate(double dt) {
  if (this->level == nullptr)
    return;

  this->level->update(dt);

  if (this->progress != nullptr)
    this->progress->recordPlayTime(dt);
}

void GameScene::onPostFixedUpdate(double dt) {
  if (this->level != nullptr) {
    this->level->postPhysics(static_cast<float>(dt));

    if (this->playerDashTrailListener != nullptr)
      this->playerDashTrailListener->update(static_cast<float>(dt));

    if (this->playerDashScreenListener != nullptr)
      this->playerDashScreenListener->update(static_cast<float>(dt));
    if (this->strawberryPulseListener != nullptr)
      this->strawberryPulseListener->update(static_cast<float>(dt));

    if (this->cameraOverride.has_value()) {
      this->camera.setPosition(*this->cameraOverride);
    } else {
      this->camera.update(static_cast<float>(dt),
                          this->level->getPlayer().getCameraFocus(),
                          this->level->getCurrentRoom().getCameraOffset());
    }

    const std::set<std::string> flags = this->progress != nullptr
                                            ? this->progress->getSessionFlags()
                                            : std::set<std::string>{};

    const BackdropContext backdropContext{
        .levelName = this->level->getCurrentRoom().getAsset().getName(),
        .flags = &flags,
        .transitioning = this->level->isSwitchingLevel(),
        .dreaming = false,
        .cameraX = this->camera.getPosition().getX(),
    };
    this->backdropBackground.update(static_cast<float>(dt), backdropContext);
    this->backdropForeground.update(static_cast<float>(dt), backdropContext);

    if (this->playerDeathEffectListener != nullptr)
      this->playerDeathEffectListener->update(static_cast<float>(dt));

    if (this->screenEffects != nullptr)
      this->screenEffects->update(dt);

    if (this->playerDeathTransitionListener != nullptr)
      this->playerDeathTransitionListener->update(static_cast<float>(dt));

    if (this->progress != nullptr)
      this->progress->updateCurrentLevel(
          this->level->getCurrentRoom().getAsset().getName());

    this->updateChapterAudio();
  }

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles != nullptr)
    particles->update(static_cast<float>(dt));
}

void GameScene::onUpdate(const FrameInfo &frame) {
  if (this->cutsceneDirector != nullptr)
    this->cutsceneDirector->update(frame.realDelta);

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr)
    audio->update(frame.realDelta);

  if (this->screenFade != nullptr)
    this->screenFade->update(frame.realDelta);

  if (this->level != nullptr)
    this->level->updateVisuals(frame.realDelta);
}

void GameScene::present(const FrameInfo &frame) {
  if (this->level == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  this->level->present(frame.interpolationAlpha);
  particles->present(frame.interpolationAlpha);

  WorldView &view = this->getViews().front();
  const math::Vec2 renderCamera =
      this->camera.getRenderPosition(frame.interpolationAlpha);
  view.view2D.position = renderCamera;
  view.view2D.size = this->camera.getViewSize();

  render::ViewLayer *gameplayLayer = nullptr;
  for (render::RenderGroup &group : view.groups) {
    if (gameplayLayer != nullptr)
      break;

    for (render::ViewLayer &layer : group.layers) {
      if (layer.renderLayer != static_cast<int>(GameRenderLayer::Gameplay))
        continue;

      gameplayLayer = &layer;
      break;
    }
  }
  if (gameplayLayer != nullptr) {
    if (this->playerDashScreenListener != nullptr)
      this->playerDashScreenListener->fillBursts(
          gameplayLayer->postProcess.distortionBursts);
    if (this->strawberryPulseListener != nullptr)
      this->strawberryPulseListener->appendBursts(
          gameplayLayer->postProcess.distortionBursts);
  }

  CameraZoom *zoom = this->getService<CameraZoom>();
  if (zoom != nullptr) {
    zoom->update(frame.simulationDelta);
    view.zoom.scale = zoom->getZoom();
    view.zoom.targetScale = zoom->getTargetZoom();
    view.zoom.focus = zoom->getFocus();
  }

  if (!view.groups.empty()) {
    const render::ViewRaster raster =
        render::resolveViewRaster(view, view.groups.front(), view.view2D);
    this->level->updateVisibility(raster.extractionView.position,
                                raster.extractionView.size);

    std::vector<LightSource> lights;
    for (LightEmitter *emitter : this->getEntities<LightEmitter>()) {
      LightSource light;
      if (emitter->getLight(light))
        lights.push_back(light);
    }

    std::vector<BloomSource> blooms;
    for (BloomEmitter *emitter : this->getEntities<BloomEmitter>()) {
      BloomSource bloom;
      if (emitter->getBloom(bloom))
        blooms.push_back(bloom);
    }

    auto lighting = std::make_shared<LightingData>();
    lighting->darkness = this->level->getCurrentRoom().getAsset().isDark()
                             ? DARK_ROOM_ALPHA
                             : BASE_LIGHTING_ALPHA;
    lighting->lights = std::move(lights);
    lighting->blooms = std::move(blooms);

    for (render::ViewLayer &layer : view.groups.front().layers) {
      if (layer.renderLayer != static_cast<int>(GameRenderLayer::Gameplay))
        continue;
      layer.data = std::move(lighting);
      break;
    }
  }
}

void GameScene::updateChapterAudio() {
  if (this->level == nullptr || this->mapKey != "1-ForsakenCity")
    return;

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio == nullptr)
    return;

  const LevelAsset &asset = this->level->getCurrentRoom().getAsset();
  if (asset.getName() == this->audioLevelName)
    return;
  this->audioLevelName = asset.getName();

  if (!asset.getAltMusic().empty()) {
    audio->setMusic(MUSIC_CHAPTER1_THEO, MUSIC_VOLUME);
    return;
  }

  const std::vector<std::string> paths{
      MUSIC_CHAPTER1_PIANO,
      MUSIC_CHAPTER1_SYNTHS,
      MUSIC_CHAPTER1_PERC,
      "",
  };
  const std::vector<bool> enabled{
      asset.isMusicLayerEnabled(0),
      asset.isMusicLayerEnabled(1),
      asset.isMusicLayerEnabled(2),
      asset.isMusicLayerEnabled(3),
  };
  audio->setLayeredMusic(paths, enabled, MUSIC_VOLUME);
}

Level &GameScene::getLevel() { return *this->level; }

void GameScene::setBackgroundSnowAlpha(float alpha) {
  this->backdropBackground.setSnowAlpha(alpha);
}

void GameScene::setForegroundSnowAlpha(float alpha) {
  this->backdropForeground.setSnowAlpha(alpha);
}

math::Vec2 GameScene::getCameraPosition() const {
  return this->camera.getPosition();
}

void GameScene::setCameraOverride(const math::Vec2 &position) {
  this->cameraOverride = position;
  this->camera.setPosition(position);
}

void GameScene::clearCameraOverride() { this->cameraOverride.reset(); }

void GameScene::completeArea() {
  if (this->progress == nullptr || !this->progress->hasActiveSave())
    return;

  this->progress->completeArea();
  this->returnToOverworld();
}

void GameScene::snapCameraToPlayer() {
  if (this->level == nullptr)
    return;

  const Room &room = this->level->getCurrentRoom();
  const LevelAsset &asset = room.getAsset();

  this->camera.setBounds(
      static_cast<float>(asset.getX()), static_cast<float>(asset.getY()),
      static_cast<float>(asset.getWidth()), room.getCameraBoundsHeight());
  this->camera.snapTo(this->level->getPlayer().getFoot(),
                      room.getCameraOffset());
}

} // namespace celeste::game
