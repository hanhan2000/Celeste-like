#include "game/scene/scene.h"

#include "game/map/level.h"

#include <cmath>
#include <cstdio>
#include <memory>

GameScene::~GameScene() {
  this->levelTransition.reset();
  this->map.reset();
  this->clearEntities();
}

void GameScene::open() {
  this->particles.clear();

  if (!this->textureAtlas.load(this->assetMananger,
                               "atlases/Gameplay0/index.json"))
    std::fprintf(stderr, "TextureAtlas 加载失败\n");

  if (!this->particleTypes.load(this->textureAtlas))
    std::fprintf(stderr, "ParticleTypes 加载失败\n");

  if (!this->backdropPainter.load(this->mapAsset->getStyleBackgrounds(),
                                  this->mapAsset->getStyleForegrounds(),
                                  this->textureAtlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  this->map = std::make_unique<Map>(*this->mapAsset, *this,
                                    this->assetMananger, this->textureAtlas,
                                    this->particles, this->particleTypes);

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

  this->map->getPlayer().bind(this->inputController);
}

void GameScene::update(double dt) {
  this->map->update(dt);

  this->particles.update(dt);
}

void GameScene::present(const RenderFrame &frame) {
  this->map->present(frame.alpha);
  this->particles.present(frame.alpha);

  this->levelTransition->update();

  const Level &level = this->map->getCurrentLevel();

  this->camera.update(frame.frameDelta,
                      this->map->getPlayer().getRenderFoot(),
                      level.getCameraOffset());
}

void GameScene::render(Paint &paint) {
  const Vec2 &cam = this->camera.getPosition();

  this->backdropPainter.draw(paint, this->camera);

  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  this->particles.draw(paint);

  this->map->render(paint, cam, this->camera.getViewSize());

  paint.pop();
}

Map &GameScene::getMap() { return *this->map; }
