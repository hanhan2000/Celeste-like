#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "game/asset/map_asset.h"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

class Autotiler {
private:
  struct Masked {
    std::array<uint8_t, 9> mask{};
    std::vector<Subtexture> tiles;
  };

  struct TerrianType {
    char id = 0;

    std::string ignore;
    std::vector<Masked> masked;
    std::vector<Subtexture> center;
    std::vector<Subtexture> padded;
  };

  std::unordered_map<char, TerrianType> lookup;

  bool checkTile(const TerrianType &terrian, const Level &level,
                 const std::vector<char> &cells, int x, int y) const;

  const std::vector<Subtexture> *
  pickTiles(const TerrianType &terrian, const Level &level,
            const std::vector<char> &cells, int x, int y) const;

public:
  struct TileMap {
    int cols = 0;
    int rows = 0;
    std::vector<Subtexture> tiles;
  };

  bool load(AssetManager &assetManager, const std::string &path,
            const std::string &kind = "foreground");

  TileMap generate(const Level &level, const std::vector<char> &cells) const;
};
