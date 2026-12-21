#include "game/scene/scene.h"

#include "engine/asset/asset.h"
#include "engine/asset/asset_scope.h"
#include "engine/audio/audio_manager.h"
#include "engine/effect/screen_effects.h"
#include "engine/event/event_manager.h"
#include "engine/particle/particle_manager.h"
#include "engine/scene/scene_context.h"
#include "game/asset/map_asset.h"
#include "game/asset/texture_atlas.h"
#include "game/dialogue/dialogue.h"
#include "game/entity/player.h"
#include "game/event/player_dead.h"
#include "game/event/player_respawn.h"
#include "game/effect/screen_fade.h"
#include "game/listener/player_death_effect_listener.h"
#include "game/listener/player_dash_trail_listener.h"
#include "game/listener/player_death_transition_listener.h"
#include "game/listener/particle_listener.h"
#include "game/listener/sound_listener.h"
#include "game/map/level.h"
#include "game/map/map.h"
#include "game/particle/particle_presets.h"
#include "game/render/camera_zoom.h"
#include "game/save/save_data.h"
#include "game/save/save_manager.h"
#include "game/scene/particle_canvas_item.h"
#include "game/scene/ui_config.h"

#include <cstdio>
#include <memory>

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

} // namespace

GameScene::GameScene() : Scene(makeUiViewport()) {
  this->addService<EventManager>();
  this->addService<ParticleManager>();
  this->addService<Dialogue>(*this, "dialogue/prologue.json");
  this->addService<CameraZoom>();
}

GameScene::~GameScene() {
  this->deathSubscription = {};
  this->respawnSubscription = {};
  this->playerDeathTransitionListener.reset();
  this->screenEffects.reset();
  this->screenFade.reset();
  this->playerDeathEffectListener.reset();
  this->playerDashTrailListener.reset();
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

  render::WorldView view;
  view.world = &this->getRenderWorld();
  view.viewport = render::ViewportConfig{
      .width = 320,
      .height = 180,
      .pixelSnap = true,
      .fit = render::ViewportConfig::Fit::INTEGER_SCALE,
      .filter = render::ViewportConfig::Filter::NEAREST,
  };
  view.view2D = render::View2D{{0.0f, 0.0f}, {320.0f, 180.0f}};
  view.settings.render3D = false;
  this->addView(view);

  SaveManager *saves = this->getService<SaveManager>();

  this->mapKey = DEFAULT_MAP_ID;
  std::string startLevel;
  if (saves != nullptr && saves->isActive()) {
    const SaveData &save = saves->getData();
    if (save.currentSession && save.currentSession->inArea) {
      this->mapKey = save.currentSession->mapKey;
      startLevel = save.currentSession->level;
    } else {
      this->mapKey = save.lastArea;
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

  if (!this->backdropPainter.load(mapAsset->getStyleBackgrounds(),
                                  mapAsset->getStyleForegrounds(), *atlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->backdropPainter.setOrder(0);
  this->backdropPainter.attach(this->getCanvasSpace());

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
  return true;
}

void GameScene::onEnter() {
  if (this->screenFade == nullptr)
    return;

  this->screenFade->snapTo(1.0f);
  this->screenFade->fadeTo(0.0f, ENTER_FADE_SECONDS);
}

void GameScene::onExit() {
  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive())
    return;

  if (!saves->save())
    std::fprintf(stderr, "保存进度失败\n");
}

void GameScene::onUpdate(double dt) {
  if (this->map == nullptr)
    return;

  this->map->update(dt);

  SaveManager *saves = this->getService<SaveManager>();
  if (saves != nullptr && saves->isActive())
    saves->addPlayTime(dt);
}

void GameScene::postPhysics(double dt) {
  if (this->map != nullptr) {
    this->map->postPhysics(static_cast<float>(dt));

    if (this->playerDashTrailListener != nullptr)
      this->playerDashTrailListener->update(static_cast<float>(dt));

    if (this->playerDeathEffectListener != nullptr)
      this->playerDeathEffectListener->update(static_cast<float>(dt));

    if (this->screenEffects != nullptr)
      this->screenEffects->update(dt);

    if (this->playerDeathTransitionListener != nullptr)
      this->playerDeathTransitionListener->update(static_cast<float>(dt));

    this->updateSaveSession();
    this->checkAreaCompletion();
  }

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles != nullptr)
    particles->update(static_cast<float>(dt));
}

void GameScene::present(const FrameInfo &frame) {
  if (this->screenFade != nullptr)
    this->screenFade->update(frame.frameDelta);

  if (this->map == nullptr || this->levelTransition == nullptr)
    return;

  ParticleManager *particles = this->getService<ParticleManager>();
  if (particles == nullptr)
    return;

  this->map->present(frame.alpha);
  particles->present(frame.alpha);

  this->levelTransition->update();

  const Level &level = this->map->getCurrentLevel();

  this->camera.update(frame.frameDelta, this->map->getPlayer().getRenderFoot(),
                      level.getCameraOffset());

  WorldView &view = this->getViews().front();
  view.view2D.position = this->camera.getPosition();
  view.view2D.size = this->camera.getViewSize();

  CameraZoom *zoom = this->getService<CameraZoom>();
  if (zoom != nullptr) {
    zoom->update(frame.frameDelta);
    view.zoom.scale = zoom->getZoom();
    view.zoom.targetScale = zoom->getTargetZoom();
    view.zoom.focus = zoom->getFocus();
  }

  this->map->updateVisibility(this->camera.getPosition(),
                              this->camera.getViewSize());
}

Map &GameScene::getMap() { return *this->map; }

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

void GameScene::checkAreaCompletion() {
  if (this->map == nullptr)
    return;

  SaveManager *saves = this->getService<SaveManager>();
  if (saves == nullptr || !saves->isActive() || saves->isAreaCompleted())
    return;

  const Level &level = this->map->getCurrentLevel();
  const LevelAsset &asset = level.getAsset();
  float bridgeEnd = 0.0f;
  bool found = false;

  for (const EntityData &entity : asset.getEntities()) {
    if (entity.name != "bridge")
      continue;

    bridgeEnd = static_cast<float>(asset.getX()) + entity.x + entity.width;
    found = true;
    break;
  }

  if (!found)
    return;
  if (this->map->getPlayer().getFoot().getX() < bridgeEnd)
    return;

  saves->completeCurrentArea();
  if (!saves->save())
    std::fprintf(stderr, "保存章节完成失败\n");
}

} // namespace celeste::game
