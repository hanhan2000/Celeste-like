#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/map_asset.h"
#include "engine/physics/physics.h"
#include "engine/render/paint.h"
#include "engine/scenes/scene.h"

#include "game/entity/player.h"

class GameScene : public Scene {
private:
  Physics2D physics;

  Player player;

  MapAsset *map;
  int currentLevel = 1;

  Texture *tilesets;

public:
  GameScene(AssetManager &assetMananger, MapAsset *map, Texture *tilesets)
      : player(&assetMananger), map(map), tilesets(tilesets) {}

  void open() override;

  void update(double dt) override;

  void render(Paint &paint) override;

  virtual void present(float alpha);

  Player *getPlayer() { return &this->player; }
};
