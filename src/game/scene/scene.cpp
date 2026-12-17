#include "game/scene/scene.h"

#include "engine/physics/physics.h"
#include "game/asset/map_asset.h"
#include "game/entity/obstacle/snow_wall.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <utility>

void GameScene::open() {
  const Level &level = this->map->getLevels().at(this->currentLevel);

  this->particles.clear();

  this->camera.setViewSize(320.0f, 180.0f);
  this->camera.setBounds(static_cast<float>(level.getX()),
                         static_cast<float>(level.getY()),
                         static_cast<float>(level.getWidth()),
                         static_cast<float>(level.getHeight()));

  if (!this->textureAtlas.load(this->assetMananger,
                               "atlases/Gameplay0/index.json"))
    std::fprintf(stderr, "TextureAtlas 加载失败\n");

  if (!this->particleTypes.load(this->textureAtlas))
    std::fprintf(stderr, "ParticleTypes 加载失败\n");

  if (!this->levelPainter.load(this->assetMananger, level, this->textureAtlas))
    std::fprintf(stderr, "LevelPainter 加载失败\n");

  if (!this->backdropPainter.load(this->map->getStyleBackgrounds(),
                                  this->map->getStyleForegrounds(),
                                  this->textureAtlas))
    std::fprintf(stderr, "BackdropPainter 加载失败\n");

  physics.setTerrian(&this->map->getLevels().at(this->currentLevel));
  physics.addBody(this->player.getBody());
  this->createObstacles(level);
  this->createDecorations(level);
}

void GameScene::createObstacles(const Level &level) {
  for (const EntityData &entity : level.getEntities()) {
    if (entity.name != "introCrusher")
      continue;

    if (entity.nodes.empty())
      continue;

    if (entity.width <= 0.0f || entity.height <= 0.0f)
      continue;

    const Vec2 start{static_cast<float>(level.getX()) + entity.x,
                     static_cast<float>(level.getY()) + entity.y};
    const Vec2 end{static_cast<float>(level.getX()) + entity.nodes[0].x,
                   static_cast<float>(level.getY()) + entity.nodes[0].y};

    auto obstacle = std::make_unique<SnowWall>(
        this->assetMananger, this->particles, this->particleTypes, start, end,
        entity.width, entity.height);

    this->physics.addBody(obstacle->getBody());
    this->obstacles.push_back(std::move(obstacle));
  }
}

void GameScene::createDecorations(const Level &level) {
  for (const EntityData &entity : level.getEntities()) {
    if (entity.name == "lamp") {
      const Vec2 position{static_cast<float>(level.getX()) + entity.x,
                          static_cast<float>(level.getY()) + entity.y};

      this->lamps.push_back(std::make_unique<Lamp>(
          position, entity.getBool("broken"), this->textureAtlas));
      continue;
    }

    if (entity.name != "wire")
      continue;

    if (entity.nodes.empty())
      continue;

    const Vec2 from{static_cast<float>(level.getX()) + entity.x,
                    static_cast<float>(level.getY()) + entity.y};
    const Vec2 to{static_cast<float>(level.getX()) + entity.nodes[0].x,
                  static_cast<float>(level.getY()) + entity.nodes[0].y};

    this->wires.push_back(
        std::make_unique<Wire>(from, to, entity.getBool("above")));
  }
}

void GameScene::update(double dt) {
  this->player.update(dt);
  this->physics.step(dt);

  for (auto &obstacle : this->obstacles) {
    obstacle->checkTrigger(this->player);
    obstacle->update(dt);
  }

  for (auto &wire : this->wires)
    wire->update(dt);

  this->player.lastUpdate(dt);

  this->levelPainter.update(dt);

  this->particles.update(dt);
}

void GameScene::present(float alpha) {
  this->physics.present(alpha);
  this->camera.follow(this->player.getCenter());
}

void GameScene::render(Paint &paint) {
  const Vec2 &cam = this->camera.getPosition();

  this->backdropPainter.drawBackgrounds(paint, this->camera);

  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  // 最终层级由 Renderer 按 depth 排序决定
  this->levelPainter.drawBackground(paint);
  this->particles.draw(paint);

  for (auto &wire : this->wires)
    wire->draw(paint);

  for (auto &lamp : this->lamps)
    lamp->draw(paint);

  this->player.draw(paint);

  for (auto &obstacle : this->obstacles)
    obstacle->draw(paint);

  this->levelPainter.drawForeground(paint);

  paint.pop();

  this->backdropPainter.drawForegrounds(paint, this->camera);
}
