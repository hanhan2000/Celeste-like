#include "game/asset/autotiler.h"
#include "engine/asset/asset_scope.h"
#include "engine/render/texture.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

bool Autotiler::load(AssetScope &assets, const std::string &path,
                     const std::string &kind) {
  std::ifstream file(assets.getManager().getPath(path));
  if (!file.is_open())
    return false;

  nlohmann::json root;
  try {
    file >> root;
  } catch (const nlohmann::json::exception &) {
    return false;
  }

  auto stringField = [](const nlohmann::json &j, const char *key) {
    if (!j.contains(key) || !j[key].is_string())
      return std::string();

    return j[key].get<std::string>();
  };

  struct Raw {
    std::string id;
    std::string texture;
    std::string copy;
    std::string ignores;
    nlohmann::json sets;
  };

  std::unordered_map<std::string, Raw> raws;

  for (const auto &[key, value] : root.items()) {
    if (stringField(value, "kind") != kind)
      continue;

    Raw raw;
    raw.id = stringField(value, "id");
    raw.texture = stringField(value, "texture");
    raw.copy = stringField(value, "copy");
    raw.ignores = stringField(value, "ignores");
    raw.sets = value.contains("sets") ? value["sets"] : nlohmann::json::array();
    raws.emplace(key, std::move(raw));
  }

  for (const auto &[key, raw] : raws) {
    const nlohmann::json *sets = &raw.sets;

    if (sets->empty() && !raw.copy.empty()) {
      const auto it = raws.find(kind + ":" + raw.copy);

      if (it != raws.end())
        sets = &it->second.sets;
    }

    Texture *texture = assets.load<Texture>(
        "tilesets/" + kind + "_" + raw.id + "_" + raw.texture + ".png");
    if (texture == nullptr)
      continue;

    TerrianType type;
    type.id = raw.id[0];
    type.ignore = raw.ignores;

    for (const auto &set : *sets) {
      std::vector<Subtexture> tiles;
      std::string token;

      const std::string tilesText = stringField(set, "tiles");
      std::istringstream stream(tilesText);

      while (std::getline(stream, token, ';')) {
        const auto comma = token.find(",");

        if (comma == std::string::npos)
          continue;

        const int col = std::stoi(token.substr(0, comma));
        const int row = std::stoi(token.substr(comma + 1));

        tiles.emplace_back(texture, 8.0f, 8.0f, 8.0f, 8.0f,
                           static_cast<float>(col) * 8.0f,
                           static_cast<float>(row) * 8.0f);
      }

      const std::string maskText = stringField(set, "mask");

      if (maskText == "center") {
        type.center = std::move(tiles);
        continue;
      }

      if (maskText == "padding") {
        type.padded = std::move(tiles);
        continue;
      }

      Masked masked;
      int n = 0;
      for (char c : maskText) {
        if (n >= 9)
          break;

        if (c == '0')
          masked.mask[n++] = 0;
        else if (c == '1')
          masked.mask[n++] = 1;
        else if (c == 'x' || c == 'X')
          masked.mask[n++] = 2;
      }

      masked.tiles = std::move(tiles);
      type.masked.push_back(std::move(masked));
    }

    std::sort(type.masked.begin(), type.masked.end(),
              [](const Masked &a, const Masked &b) {
                auto count = [](const Masked &m) {
                  int n = 0;
                  for (uint8_t v : m.mask)
                    n += (v == 2);

                  return n;
                };
                return count(a) < count(b);
              });

    this->lookup.emplace(type.id, std::move(type));
  }

  return !this->lookup.empty();
}

const std::vector<Subtexture> *
Autotiler::pickTiles(const TerrianType &terrian, const std::vector<char> &cells,
                     int cols, int rows, int x, int y, bool clamp) const {
  uint8_t adjacent[9];
  bool allSolid = true;
  int i = 0;

  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      const bool solid =
          this->checkTile(terrian, cells, cols, rows, x + dx, y + dy, clamp);

      adjacent[i++] = solid ? 1 : 0;

      if (solid)
        continue;

      allSolid = false;
    }
  }

  if (allSolid) {
    const bool padded =
        !this->checkTile(terrian, cells, cols, rows, x - 2, y, clamp) ||
        !this->checkTile(terrian, cells, cols, rows, x + 2, y, clamp) ||
        !this->checkTile(terrian, cells, cols, rows, x, y - 2, clamp) ||
        !this->checkTile(terrian, cells, cols, rows, x, y + 2, clamp);

    return padded ? &terrian.padded : &terrian.center;
  }

  for (const Masked &masked : terrian.masked) {
    bool match = true;

    for (int k = 0; k < 9 && match; k++)
      if (masked.mask[k] != 2 && masked.mask[k] != adjacent[k])
        match = false;

    if (match)
      return &masked.tiles;
  }

  return nullptr;
}

bool Autotiler::checkTile(const TerrianType &terrian,
                          const std::vector<char> &cells, int cols, int rows,
                          int x, int y, bool clamp) const {
  if (cols <= 0 || rows <= 0)
    return false;

  if (clamp) {
    x = std::clamp(x, 0, cols - 1);
    y = std::clamp(y, 0, rows - 1);
  } else if (x < 0 || y < 0 || x >= cols || y >= rows)
    return false;

  const char c = cells[static_cast<size_t>(y) * cols + x];
  if (c == '0' || c == '\0')
    return false;

  const bool ignore =
      terrian.id != c && (terrian.ignore.find(c) != std::string::npos ||
                          terrian.ignore.find('*') != std::string::npos);

  return !ignore;
}

Autotiler::TileMap Autotiler::generateGrid(const std::vector<char> &cells,
                                           int cols, int rows,
                                           bool clamp) const {
  TileMap result;
  if (cols <= 0 || rows <= 0)
    return result;

  result.cols = cols;
  result.rows = rows;
  result.tiles.resize(static_cast<size_t>(cols) * rows);

  if (cells.size() < result.tiles.size())
    return result;

  for (int row = 0; row < rows; row++) {
    for (int col = 0; col < cols; col++) {
      const char cell = cells[static_cast<size_t>(row) * cols + col];
      if (cell == '0' || cell == '\0')
        continue;

      const auto it = this->lookup.find(cell);
      if (it == this->lookup.end())
        continue;

      const std::vector<Subtexture> *tiles =
          this->pickTiles(it->second, cells, cols, rows, col, row, clamp);
      if (tiles == nullptr || tiles->empty())
        continue;

      const size_t pick = (static_cast<size_t>(col) * 73856093u ^
                           static_cast<size_t>(row) * 19349663u) %
                          tiles->size();

      result.tiles[static_cast<size_t>(row) * cols + col] = (*tiles)[pick];
    }
  }

  return result;
}

Autotiler::TileMap Autotiler::generate(const LevelAsset &level,
                                       const std::vector<char> &cells) const {
  return this->generateGrid(cells, level.getCols(), level.getRows(), true);
}

Autotiler::TileMap Autotiler::generateBox(char id, int cols, int rows) const {
  if (cols <= 0 || rows <= 0)
    return {};

  if (!this->lookup.contains(id))
    return {};

  const std::vector<char> cells(static_cast<size_t>(cols) * rows, id);
  return this->generateGrid(cells, cols, rows, false);
}

} // namespace celeste::game
