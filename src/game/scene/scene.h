#pragma once

#include "engine/asset/map_asset.h"
#include "engine/scenes/scene.h"

#include "game/entity/player.h"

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
