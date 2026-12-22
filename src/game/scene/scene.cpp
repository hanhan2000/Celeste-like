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
#include "game/cutscene/cutscene_runner.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/player.h"
#include "game/effect/backdrop_context.h"
#include "game/event/player_dead.h"
#include "game/event/player_respawn.h"
#include "game/effect/screen_fade.h"
#include "game/listener/player_death_effect_listener.h"
#include "game/listener/player_dash_trail_listener.h"
#include "game/listener/player_dash_screen_listener.h"
#include "game/listener/player_death_transition_listener.h"
#include "game/listener/particle_listener.h"
#include "game/listener/sound_listener.h"
#include "game/map/level.h"
#include "game/map/map.h"
#include "game/overworld/overworld_scene.h"
#include "game/particle/particle_presets.h"
#include "game/render/camera_zoom.h"
#include "game/render/render_layer.h"
#include "game/save/save_data.h"
#include "game/save/save_manager.h"
#include "game/scene/particle_canvas_item.h"
#include "game/scene/pause_menu_layer.h"
#include "game/scene/ui_config.h"

#include <cstdio>
#include <memory>
#include <set>
#include <string>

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
  this->cutsceneRunner.reset();
  this->deathSubscription = {};
  this->respawnSubscription = {};
  this->playerDeathTransitionListener.reset();
  this->screenEffects.reset();
  this->screenFade.reset();
  this->playerDeathEffectListener.reset();
  this->playerDashTrailListener.reset();
  this->playerDashScreenListener.reset();
  this->levelTransition.reset();
  this->map.reset();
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

  this->mapKey = DEFAULT_MAP_ID;
  std::string startLevel;
  if (saves != nullptr && saves->isActive()) {
    const auto session = saves->getSession();
    if (session && session->inArea) {
      this->mapKey = session->mapKey;
      startLevel = session->level;
    } else {
      this->mapKey = saves->getLastArea();
      saves->beginAreaSession();
    }
  }

  TextureAtlas *atlas =
      context.getAssets().load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas == nullptr)
    return false;

  this->particlePresets = std::make_unique<ParticlePresets>();
  if (!this->particlePresets->load(*atlas))
    return false;

  particles->clear();

  this->particleListener = std::make_unique<ParticleListener>(
      *particles, *this->particlePresets, this->random);
  this->particleListener->subscribe(*events);

  const std::string mapPath = "map/" + this->mapKey + ".bin";
  MapAsset *mapAsset = context.getAssets().load<MapAsset>(mapPath);
  if (mapAsset == nullptr)
    return false;

  if (!this->backdropBackground.load(mapAsset->getStyleBackgrounds(),
                                     mapAsset->getStyleForegrounds(), *atlas) ||
      !this->backdropForeground.load(mapAsset->getStyleBackgrounds(),
                                     mapAsset->getStyleForegrounds(), *atlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->backdropBackground.setOrder(0);
  this->backdropBackground.attach(
      this->getRenderLayer(static_cast<int>(GameRenderLayer::Background))
          .getCanvasSpace());
  this->backdropForeground.setOrder(0);
  this->backdropForeground.attach(
      this->getRenderLayer(static_cast<int>(GameRenderLayer::Foreground))
          .getCanvasSpace());

  this->particleCanvasItem = std::make_unique<ParticleCanvasItem>(*particles);
  this->particleCanvasItem->setOrder(1);
  this->particleCanvasItem->attach(this->getCanvasSpace());

  this->map = std::make_unique<Map>(*mapAsset, *this, startLevel);

  this->soundListener = std::make_unique<SoundListener>(
      *audio, *assets, *this->map, this->random);
  this->soundListener->subscribe(*events);

  this->playerDeathEffectListener = std::make_unique<PlayerDeathEffectListener>(
      context.getAssets(), this->getCanvasSpace(),
      this->map->getPlayer().getOrder() + 1);
  this->playerDeathEffectListener->subscribe(*events);

  this->playerDashTrailListener =
      std::make_unique<PlayerDashTrailListener>(
          this->map->getPlayer(), this->getCanvasSpace(),
          this->map->getPlayer().getOrder() - 1);
  this->playerDashTrailListener->subscribe(*events);

  render::CameraShake *cameraShake =
      this->getViews().front().cameraEffects.get<render::CameraShake>();
  if (cameraShake != nullptr) {
    this->playerDashScreenListener =
        std::make_unique<PlayerDashScreenListener>(this->map->getPlayer(),
                                                   *cameraShake);
    this->playerDashScreenListener->subscribe(*events);
  }

  this->screenEffects =
      std::make_unique<effect::ScreenEffects>(
          this->getUiLayer().getCanvasSpace());
  this->screenFade =
      std::make_unique<ScreenFade>(this->getUiLayer().getCanvasSpace());

  this->playerDeathTransitionListener =
      std::make_unique<PlayerDeathTransitionListener>(
          context.getAssets(), *this->screenEffects,
          context.getInputRouter(), *this->map);
  this->playerDeathTransitionListener->subscribe(*events);

  this->respawnSubscription = events->subscribe<PlayerRespawnEvent>(
      [this](const PlayerRespawnEvent &) { this->snapCameraToPlayer(); });
  this->deathSubscription = events->subscribe<PlayerDeadEvent>(
      [this](const PlayerDeadEvent &) {
        SaveManager *saves = this->getService<SaveManager>();
        if (saves != nullptr && saves->isActive())
          saves->addDeath();
      });

  const render::WorldView &mainView = this->getViews().front();
  this->camera.setViewSize(mainView.view2D.size.getX(),
                           mainView.view2D.size.getY());
  this->snapCameraToPlayer();

  this->levelTransition =
      std::make_unique<LevelTransition>(*this->map, this->camera);

  this->map->getPlayer().bind(context.getInput());

  input::Action pause;
  pause.set(input::ActionType::PRESS, [this] { this->openPauseMenu(); });
  context.getInput().getMapping().bind(input::KeyCode::KEY_ESCAPE, pause);
  return true;
}

void GameScene::onEnter() {
  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr) {
    audio->setMusic(MUSIC_PROLOGUE, MUSIC_VOLUME);
    audio->setAmbience(AMBIENCE_PROLOGUE, AMBIENCE_VOLUME);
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

  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive())
    return;

  if (!saves->save())
    std::fprintf(stderr, "保存进度失败\n");
}

void GameScene::returnToOverworld() {
  if (this->leaving || this->screenFade == nullptr)
    return;

  this->leaving = true;
  this->screenFade->fadeTo(1.0f, 0.3f, [this] {
    // 原版“返回地图”（Level.ReturnMapHint）会先把 InArea 置为 false，
    // 这样之后选档进入章节选择而不是直接恢复关卡。
    SaveManager *saves = this->getService<SaveManager>();
    if (saves != nullptr)
      saves->leaveArea();

    SceneManager &scenes = this->getContext().getSceneManager();
    if (!scenes.requestChange([] { return std::make_unique<OverworldScene>(); })) {
      this->leaving = false;
      if (this->screenFade != nullptr)
        this->screenFade->fadeTo(0.0f, 0.3f);
    }
  });
}

void GameScene::openPauseMenu() {
  if (this->pauseOpen || this->leaving || this->isCutscenePlaying())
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
  if (this->map == nullptr)
    return;

  PlayerInput &input = this->map->getPlayer().getInput();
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
  if (this->map == nullptr)
    return;

  this->map->update(dt);

  const Level &level = this->map->getCurrentLevel();
  const float darkness =
      level.getAsset().isDark() ? DARK_ROOM_ALPHA : BASE_LIGHTING_ALPHA;
  this->getCanvasSpace().setLightingDarkness(darkness);
  this->map->getPlayer().getLight().setIntensity(darkness);

  SaveManager *saves = this->getService<SaveManager>();
  if (saves != nullptr && saves->isActive())
    saves->addPlayTime(dt);
}

void GameScene::onPostFixedUpdate(double dt) {
  if (this->map != nullptr) {
    this->map->postPhysics(static_cast<float>(dt));

    if (this->playerDashTrailListener != nullptr)
      this->playerDashTrailListener->update(static_cast<float>(dt));

    if (this->playerDashScreenListener != nullptr)
      this->playerDashScreenListener->update(static_cast<float>(dt));

    if (this->levelTransition != nullptr)
      this->levelTransition->update();

    if (this->cameraOverride.has_value()) {
      this->camera.setPosition(*this->cameraOverride);
    } else {
      this->camera.update(static_cast<float>(dt),
                          this->map->getPlayer().getFoot(),
                          this->map->getCurrentLevel().getCameraOffset());
    }

    SaveManager *saves = this->getService<SaveManager>();
    const std::set<std::string> flags =
        saves != nullptr ? saves->getFlags() : std::set<std::string>{};

    const BackdropContext backdropContext{
        .levelName = this->map->getCurrentLevel().getAsset().getName(),
        .flags = &flags,
        .transitioning = this->map->isSwitchingLevel(),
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

    this->updateSaveSession();
  }

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles != nullptr)
    particles->update(static_cast<float>(dt));
}

void GameScene::onUpdate(const FrameInfo &frame) {
  if (this->cutsceneRunner != nullptr)
    this->cutsceneRunner->update(frame.realDelta);

  if (this->screenFade != nullptr)
    this->screenFade->update(frame.realDelta);

  if (this->map != nullptr)
    this->map->updateVisuals(frame.realDelta);
}

bool GameScene::playCutscene(std::unique_ptr<script::Script> script) {
  if (this->cutsceneRunner == nullptr)
    this->cutsceneRunner = std::make_unique<CutsceneRunner>(
        this->getContext().getInputRouter());

  return this->cutsceneRunner->play(std::move(script));
}

void GameScene::skipCutscene() {
  if (this->cutsceneRunner != nullptr)
    this->cutsceneRunner->skip();
}

bool GameScene::isCutscenePlaying() const {
  return this->cutsceneRunner != nullptr &&
         this->cutsceneRunner->isPlaying();
}

void GameScene::present(const FrameInfo &frame) {
  if (this->map == nullptr || this->levelTransition == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  this->map->present(frame.interpolationAlpha);
  particles->present(frame.interpolationAlpha);

  WorldView &view = this->getViews().front();
  const math::Vec2 renderCamera =
      this->camera.getRenderPosition(frame.interpolationAlpha);
  view.view2D.position = renderCamera;
  view.view2D.size = this->camera.getViewSize();

  if (this->playerDashScreenListener != nullptr) {
    bool filled = false;
    for (render::RenderGroup &group : view.groups) {
      if (filled)
        break;

      for (render::ViewLayer &layer : group.layers) {
        if (layer.renderLayer !=
            static_cast<int>(GameRenderLayer::Gameplay))
          continue;

        this->playerDashScreenListener->fillBursts(
            layer.postProcess.distortionBursts);
        filled = true;
        break;
      }
    }
  }

  CameraZoom *zoom = this->getService<CameraZoom>();
  if (zoom != nullptr) {
    zoom->update(frame.simulationDelta);
    view.zoom.scale = zoom->getZoom();
    view.zoom.targetScale = zoom->getTargetZoom();
    view.zoom.focus = zoom->getFocus();
  }

  if (!view.groups.empty()) {
    const render::ViewRaster raster = render::resolveViewRaster(
        view, view.groups.front(), view.view2D);
    this->map->updateVisibility(raster.extractionView.position,
                                raster.extractionView.size);
  }
}

Map &GameScene::getMap() { return *this->map; }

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
  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive())
    return;

  saves->completeCurrentArea();
  if (!saves->save())
    std::fprintf(stderr, "保存章节完成失败\n");

  this->returnToOverworld();
}

void GameScene::snapCameraToPlayer() {
  if (this->map == nullptr)
    return;

  const Level &level = this->map->getCurrentLevel();
  const LevelAsset &asset = level.getAsset();

  this->camera.setBounds(
      static_cast<float>(asset.getX()), static_cast<float>(asset.getY()),
      static_cast<float>(asset.getWidth()), level.getCameraBoundsHeight());
  this->camera.snapTo(this->map->getPlayer().getFoot(),
                      level.getCameraOffset());
}

void GameScene::updateSaveSession() {
  if (this->map == nullptr)
    return;

  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive())
    return;

  saves->updateCurrentLevel(
      this->map->getCurrentLevel().getAsset().getName());
}

} // namespace celeste::game
