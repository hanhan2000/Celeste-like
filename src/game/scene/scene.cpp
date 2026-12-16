#include "game/scene/scene.h"

#include "engine/asset/map_asset.h"
#include "engine/asset/texture.h"
#include "engine/physics/physics.h"

#include <cmath>
#include <cstdio>

void GameScene::open() {
  const Level &level = this->map->getLevels().at(this->currentLevel);

  this->camera.setViewSize(320.0f, 180.0f);
  this->camera.setBounds(static_cast<float>(level.getX()),
                         static_cast<float>(level.getY()),
                         static_cast<float>(level.getWidth()),
                         static_cast<float>(level.getHeight()));

  if (!this->autotiler.load(this->assetMananger, "tilesets/tilesets.json"))
    std::fprintf(stderr, "autotiler 加载失败\n");
  this->tileMap = this->autotiler.generate(level);

  physics.setTerrian(&this->map->getLevels().at(this->currentLevel));
  physics.addBody(this->player.getBody());
}

void GameScene::update(double dt) {
  this->player.update(dt);
  this->physics.step(dt);
  this->player.lastUpdate(dt);
}

void GameScene::present(float alpha) {
  this->physics.present(alpha);
  this->camera.follow(this->player.getCenter());
}

void GameScene::render(Paint &paint) {
  const Vec2 &cam = this->camera.getPosition();
  paint.push(-std::floor(cam.getX()), -std::floor(cam.getY()));

  const Level &level = map->getLevels().at(this->currentLevel);

  for (int row = 0; row < this->tileMap.rows; ++row) {
    for (int col = 0; col < this->tileMap.cols; ++col) {
      const Subtexture &tile =
          this->tileMap
              .tiles[static_cast<size_t>(row) * this->tileMap.cols + col];

      if (tile.isEmpty())
        continue;

      const float px =
          static_cast<float>(level.getX()) + static_cast<float>(col) * 8.0f;
      const float py =
          static_cast<float>(level.getY()) + static_cast<float>(row) * 8.0f;

      paint.draw(tile, px, py);
    }
  }

  this->player.draw(paint);

  paint.pop();
}
