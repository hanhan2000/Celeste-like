#include "game/scene/scene.h"

#include "engine/physics/physics.h"
#include "game/asset/map_asset.h"

#include <cmath>
#include <cstdio>

void GameScene::open() {
  const Level &level = this->map->getLevels().at(this->currentLevel);

  this->camera.setViewSize(320.0f, 180.0f);
  this->camera.setBounds(static_cast<float>(level.getX()),
                         static_cast<float>(level.getY()),
                         static_cast<float>(level.getWidth()),
                         static_cast<float>(level.getHeight()));

  if (!this->spriteAtlas.load(this->assetMananger,
                              "atlases/Gameplay0/index.json"))
    std::fprintf(stderr, "SpriteAtlas 加载失败\n");

  if (!this->levelPainter.load(this->assetMananger, level, this->spriteAtlas))
    std::fprintf(stderr, "LevelPainter 加载失败\n");

  if (!this->backdropPainter.load(this->map->getStyleBackgrounds(),
                                  this->map->getStyleForegrounds(),
                                  this->spriteAtlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  physics.setTerrian(&this->map->getLevels().at(this->currentLevel));
  physics.addBody(this->player.getBody());
}

void GameScene::update(double dt) {
  this->player.update(dt);
  this->physics.step(dt);
  this->player.lastUpdate(dt);

  this->levelPainter.update(dt);
}

void GameScene::present(float alpha) {
  this->physics.present(alpha);
  this->camera.follow(this->player.getCenter());
}

void GameScene::render(Paint &paint) {
  const Vec2 &cam = this->camera.getPosition();

  this->backdropPainter.drawBackgrounds(paint, this->camera);

  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  this->levelPainter.drawBackground(paint);
  this->player.draw(paint);
  this->levelPainter.drawForeground(paint);

  paint.pop();

  this->backdropPainter.drawForegrounds(paint, this->camera);
}
