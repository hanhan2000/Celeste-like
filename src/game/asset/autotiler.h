#pragma once

#include "engine/asset/asset.h"
#include "engine/render/texture.h"
#include "game/asset/level_asset.h"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::game {

class Autotiler {
public:
  struct TileMap {
    int cols = 0;
    int rows = 0;
    std::vector<render::Subtexture> tiles;
  };

private:
  struct Masked {
    std::array<uint8_t, 9> mask{};
    std::vector<render::Subtexture> tiles;
  };

  struct TerrianType {
    char id = 0;

    std::string ignore;
    std::vector<Masked> masked;
    std::vector<render::Subtexture> center;
    std::vector<render::Subtexture> padded;
  };

  std::unordered_map<char, TerrianType> lookup;

  bool checkTile(const TerrianType &terrian, const std::vector<char> &cells,
                 int cols, int rows, int x, int y, bool clamp) const;

  const std::vector<render::Subtexture> *
  pickTiles(const TerrianType &terrian, const std::vector<char> &cells,
            int cols, int rows, int x, int y, bool clamp) const;

  TileMap generateGrid(const std::vector<char> &cells, int cols, int rows,
                       bool clamp) const;

public:
  bool load(asset::AssetScope &assets, const std::string &path,
            const std::string &kind = "foreground");

  TileMap generate(const LevelAsset &level,
                   const std::vector<char> &cells) const;

  TileMap generateBox(char id, int cols, int rows) const;
};

} // namespace celeste::game
