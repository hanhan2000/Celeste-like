#pragma once

#include "asset/map_asset.h"
#include "asset/texture.h"
#include "entity/player.h"
#include "render/paint.h"
#include <utility>

class Scene {
public:
  virtual void open() {}

  virtual void update(Paint &paint) {}
};

class TitleScene : public Scene {
public:
  void open() override;
};

class GameScene : public Scene {
private:
  Player player;

  MapAsset *map;
  int currentLevel = 1;

  Texture *tilesets;

public:
  GameScene(Player player, MapAsset *map, Texture *tilesets)
      : player(std::move(player)), map(map), tilesets(tilesets) {}

  void open() override;

  void update(Paint &paint) override;
};
