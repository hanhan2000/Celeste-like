#include "game/scene/game/game_scene.h"

#include "engine/asset/asset.h"
#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_clip.h"
#include "engine/audio/audio_manager.h"
#include "engine/core/time.h"
#include "engine/effect/screen_effects.h"
#include "engine/event/event_manager.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/input/input_router.h"
#include "engine/particle/particle_manager.h"
#include "engine/render/camera_shake.h"
#include "engine/scene/scene_context.h"
#include "engine/scene/scene_manager.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/audio/audio_director.h"
#include "game/audio/audio_tracks.h"
#include "game/cutscene/cutscene_director.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/player/player.h"
#include "game/event/player_respawn.h"
#include "game/listener/particle_listener.h"
#include "game/listener/player_death_transition_listener.h"
#include "game/listener/player_transition_listener.h"
#include "game/listener/sound_listener.h"
#include "game/map/room.h"
#include "game/map/level.h"
#include "game/map/map_service.h"
#include "game/scene/overworld/overworld_scene.h"
#include "game/particle/particle_presets.h"
#include "game/render/camera_zoom.h"
#include "game/render/game_renderers.h"
#include "game/render/render_layer.h"
#include "game/save/save_manager.h"
#include "game/scene/game/game_presentation.h"
#include "game/scene/game/pause_menu_controller.h"
#include "game/scene/game/pause_menu_layer.h"
#include "game/ui/ui_config.h"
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
  this->pauseMenu.reset();
  this->presentation.reset();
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

  Dialogue *dialogue = this->getService<Dialogue>();
  CameraZoom *cameraZoom = this->getService<CameraZoom>();
  Time *time = this->getService<Time>();
  if (dialogue == nullptr || cameraZoom == nullptr || time == nullptr)
    return false;

  this->cutsceneDirector = std::make_unique<CutsceneDirector>(
      *this, *dialogue, *cameraZoom, *time, context.getInputRouter(), *events);

  this->presentation = std::make_unique<GamePresentation>(*this);
  this->level =
      std::make_unique<Level>(*mapAsset, *this, this->presentation->getCamera(),
                              startLevel);

  this->soundListener = std::make_unique<SoundListener>(
      *audio, *assets, *this->level, this->random);
  this->soundListener->subscribe(*events);

  if (!this->presentation->load(*mapAsset, *this->level, *atlas, miscAtlas))
    return false;

  this->playerDeathTransitionListener =
      std::make_unique<PlayerDeathTransitionListener>(
          context.getAssets(), this->presentation->getScreenEffects(),
          context.getInputRouter(), *this->level, this->getTaskRunner());
  this->playerDeathTransitionListener->subscribe(*events);

  this->playerTransitionListener =
      std::make_unique<PlayerTransitionListener>(this->level->getPlayer());
  this->playerTransitionListener->subscribe(*events);

  this->respawnSubscription = events->subscribe<PlayerRespawnEvent>(
      [this](const PlayerRespawnEvent &) {
        if (this->presentation != nullptr && this->level != nullptr)
          this->presentation->snapCameraToPlayer(*this->level);
      });
  const render::WorldView &mainView = this->getViews().front();
  this->presentation->getCamera().setViewSize(mainView.view2D.size.getX(),
                                              mainView.view2D.size.getY());
  this->presentation->snapCameraToPlayer(*this->level);

  this->level->getPlayer().bind(context.getInput());

  this->pauseMenu = std::make_unique<PauseMenuController>(
      *this, context.getInputRouter(), this->getContext().getSceneManager(),
      [this] { this->resetPlayerInput(); },
      [this](PauseAction action) {
        if (action == PauseAction::Retry)
          this->retryLevel();
        else if (action == PauseAction::ReturnToMap)
          this->returnToOverworld();
      });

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

  if (this->presentation != nullptr)
    this->presentation->enter();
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
  if (this->leaving || this->presentation == nullptr)
    return;

  this->leaving = true;
  if (!this->presentation->fadeTo(1.0f, 0.3f, [this] {
        if (this->progress != nullptr)
          this->progress->leaveArea();

        SceneManager &scenes = this->getContext().getSceneManager();
        if (!scenes.requestChange(
                [] { return std::make_unique<OverworldScene>(); })) {
          this->leaving = false;
          if (this->presentation != nullptr)
            this->presentation->fadeTo(0.0f, 0.3f);
        }
      }))
    this->leaving = false;
}

void GameScene::openPauseMenu() {
  if (this->leaving || (this->cutsceneDirector != nullptr &&
                        this->cutsceneDirector->isPlaying()))
    return;

  if (this->pauseMenu != nullptr)
    this->pauseMenu->open();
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

    const std::set<std::string> flags = this->progress != nullptr
                                            ? this->progress->getSessionFlags()
                                            : std::set<std::string>{};

    if (this->presentation != nullptr)
      this->presentation->update(static_cast<float>(dt), *this->level, flags);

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
    this->cutsceneDirector->update();

  AudioDirector *audio = this->getService<AudioDirector>();
  if (audio != nullptr)
    audio->update(frame.realDelta);

  if (this->presentation != nullptr && this->level != nullptr)
    this->presentation->updateVisuals(frame.realDelta, *this->level);
}

void GameScene::present(const FrameInfo &frame) {
  if (this->level == nullptr || this->presentation == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  this->presentation->present(frame, *this->level, *particles);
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
  if (this->presentation != nullptr)
    this->presentation->setBackgroundSnowAlpha(alpha);
}

void GameScene::setForegroundSnowAlpha(float alpha) {
  if (this->presentation != nullptr)
    this->presentation->setForegroundSnowAlpha(alpha);
}

math::Vec2 GameScene::getCameraPosition() const {
  if (this->presentation == nullptr)
    return {};
  return this->presentation->getCameraPosition();
}

void GameScene::setCameraOverride(const math::Vec2 &position) {
  if (this->presentation != nullptr)
    this->presentation->setCameraOverride(position);
}

void GameScene::clearCameraOverride() {
  if (this->presentation != nullptr)
    this->presentation->clearCameraOverride();
}

void GameScene::completeArea() {
  if (this->progress == nullptr || !this->progress->hasActiveSave())
    return;

  this->progress->completeArea();
  this->returnToOverworld();
}

} // namespace celeste::game
