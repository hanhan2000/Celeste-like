#include "game/scene/scene.h"

#include "engine/asset/asset.h"
#include "engine/engine.h"
#include "engine/event/event_manager.h"
#include "engine/input/controller.h"
#include "engine/particle/particle_manager.h"
#include "game/asset/map_asset.h"
#include "game/map/level.h"
#include "game/map/map.h"

#include <cmath>
#include <cstdio>
#include <memory>

GameScene::GameScene() {
  this->addService<EventManager>();
  this->addService<ParticleManager>();
}

GameScene::~GameScene() {
  this->levelTransition.reset();
  this->map.reset();
  this->clearEntities();
}

void GameScene::open() {
  AssetManager *assets = this->getEngine().getService<AssetManager>();
  InputController *input = this->getEngine().getService<InputController>();
  ParticleManager *particles = this->getService<ParticleManager>();

  if (assets == nullptr || input == nullptr || particles == nullptr)
    return;

  particles->clear();

  MapAsset *mapAsset = assets->get<MapAsset>("map/0-Intro.bin");
  if (mapAsset == nullptr)
    return;

  if (!this->textureAtlas.load(*assets, "atlases/Gameplay0/index.json"))
    std::fprintf(stderr, "TextureAtlas 加载失败\n");

  if (!this->particleTypes.load(this->textureAtlas))
    std::fprintf(stderr, "ParticleTypes 加载失败\n");

  if (!this->backdropPainter.load(mapAsset->getStyleBackgrounds(),
                                  mapAsset->getStyleForegrounds(),
                                  this->textureAtlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->map = std::make_unique<Map>(*mapAsset, *this, *assets,
                                    this->textureAtlas, *particles,
                                    this->particleTypes);

  const Level &level = this->map->getCurrentLevel();
  const LevelAsset &asset = level.getAsset();

  this->camera.setViewSize(320.0f, 180.0f);
  this->camera.setBounds(static_cast<float>(asset.getX()),
                         static_cast<float>(asset.getY()),
                         static_cast<float>(asset.getWidth()),
                         level.getCameraBoundsHeight());
  this->camera.snapTo(this->map->getPlayer().getFoot(),
                      level.getCameraOffset());

  this->levelTransition =
      std::make_unique<LevelTransition>(*this->map, this->camera);

  this->map->getPlayer().bind(*input);
}

void GameScene::update(double dt) {
  this->map->update(dt);
  this->getService<ParticleManager>()->update(dt);
}

void GameScene::present(const RenderFrame &frame) {
  this->map->present(frame.alpha);
  this->getService<ParticleManager>()->present(frame.alpha);

  this->levelTransition->update();

  const Level &level = this->map->getCurrentLevel();

  this->camera.update(frame.frameDelta, this->map->getPlayer().getRenderFoot(),
                      level.getCameraOffset());
}

void GameScene::render(Paint &paint) {
  const Vec2 &cam = this->camera.getPosition();

  this->backdropPainter.draw(paint, this->camera);

  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  this->getService<ParticleManager>()->draw(paint);

  this->map->render(paint, cam, this->camera.getViewSize());

  paint.pop();
}

Map &GameScene::getMap() { return *this->map; }
