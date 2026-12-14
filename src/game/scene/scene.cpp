#include "game/scene/scene.h"
#include "engine/physics/physics.h"

void GameScene::open() {
  physics.setTerrian(&this->map->getLevels().at(this->currentLevel));
  physics.addBody(this->player.getBody());
}

void GameScene::update(double dt) {
  this->player.update(dt);
  this->physics.step(dt);
}

void GameScene::present(float alpha) { this->physics.present(alpha); }

void GameScene::render(Paint &paint) {
  const Level &level = map->getLevels().at(this->currentLevel);

  for (int row = 0; row < level.getRows(); ++row) {
    for (int col = 0; col < level.getCols(); ++col) {
      const char cell = level.getCell(col, row);

      if (cell == '0')
        continue;

      const float px =
          static_cast<float>(level.getX()) + static_cast<float>(col) * 8.0f;
      const float py =
          static_cast<float>(level.getY()) + static_cast<float>(row) * 8.0f;

      if (cell == '1')
        paint.drawRect(px, py, 8.0f, 8.0f, 0.30f, 0.50f, 0.85f, 1.0f);
      else if (cell == '3')
        paint.drawRect(px, py, 8.0f, 8.0f, 0.35f, 0.85f, 0.45f, 1.0f);
      else
        paint.drawRect(px, py, 8.0f, 8.0f, 0.90f, 0.70f, 0.30f, 1.0f);
    }
  }

  paint.draw(this->tilesets->getId(), 0, 0, this->tilesets->getWidth(),
             this->tilesets->getHeight());

  this->player.draw(paint);
}
