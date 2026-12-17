#include "game/scene/scene.h"

#include "game/map/level.h"

#include <cmath>
#include <cstdio>
#include <memory>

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

  this->map = std::make_unique<Map>(*this->mapAsset, this->assetMananger,
                                    this->textureAtlas, this->particles,
                                    this->particleTypes);

  const LevelAsset &level = this->map->getCurrentLevel().getAsset();

  this->camera.setViewSize(320.0f, 180.0f);
  this->camera.setBounds(static_cast<float>(level.getX()),
                         static_cast<float>(level.getY()),
                         static_cast<float>(level.getWidth()),
                         static_cast<float>(level.getHeight()));
}

void GameScene::update(double dt) {
  if (this->map->isTransitioning() && !this->camera.isTransitioning())
    this->map->finishTransition();

  Level *previous = &this->map->getCurrentLevel();

  this->map->update(dt);

  Level *current = &this->map->getCurrentLevel();

  if (current != previous)
    this->beginCameraTransition();

  this->particles.update(dt);
}

void GameScene::render(Paint &paint, float frameDelta) {
  this->camera.update(frameDelta, this->map->getPlayer().getCenter());

  const Vec2 &cam = this->camera.getPosition();

  this->backdropPainter.draw(paint, this->camera);

  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  this->particles.draw(paint);

  this->map->render(paint, cam, this->camera.getViewSize());

  paint.pop();
}

void GameScene::beginCameraTransition() {
  const LevelAsset &level = this->map->getCurrentLevel().getAsset();

  this->camera.setBounds(static_cast<float>(level.getX()),
                         static_cast<float>(level.getY()),
                         static_cast<float>(level.getWidth()),
                         static_cast<float>(level.getHeight()));
  this->camera.transition(this->map->getPlayer().getCenter(),
                          GameScene::CAMERA_TRANSITION_DURATION);
}

Map &GameScene::getMap() { return *this->map; }
