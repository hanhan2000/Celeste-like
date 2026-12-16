#include "game/asset/autotiler.h"
#include "engine/asset/texture.h"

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

bool Autotiler::load(AssetManager &assetManager, const std::string &path,
                     const std::string &kind) {
  std::ifstream file(assetManager.getPath(path));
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

    Texture *texture = assetManager.get<Texture>(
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
Autotiler::pickTiles(const TerrianType &terrian, const Level &level,
                     const std::vector<char> &cells, int x, int y) const {
  uint8_t adjacent[9];
  bool allSolid = true;
  int i = 0;

  for (int dy = -1; dy <= 1; dy++) {
    for (int dx = -1; dx <= 1; dx++) {
      const bool solid =
          this->checkTile(terrian, level, cells, x + dx, y + dy);

      adjacent[i++] = solid ? 1 : 0;

      if (solid)
        continue;

      allSolid = false;
    }
  }

  if (allSolid) {
    const bool padded = !this->checkTile(terrian, level, cells, x - 2, y) ||
                        !this->checkTile(terrian, level, cells, x + 2, y) ||
                        !this->checkTile(terrian, level, cells, x, y - 2) ||
                        !this->checkTile(terrian, level, cells, x, y + 2);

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

bool Autotiler::checkTile(const TerrianType &terrian, const Level &level,
                          const std::vector<char> &cells, int x, int y) const {
  x = std::clamp(x, 0, level.getCols() - 1);
  y = std::clamp(y, 0, level.getRows() - 1);

  const char c = cells[static_cast<size_t>(y) * level.getCols() + x];
  if (c == '0' || c == '\0')
    return false;

  const bool ignore =
      terrian.id != c && (terrian.ignore.find(c) != std::string::npos ||
                          terrian.ignore.find('*') != std::string::npos);

  return !ignore;
}

Autotiler::TileMap
Autotiler::generate(const Level &level, const std::vector<char> &cells) const {
  TileMap result;

  result.cols = level.getCols();
  result.rows = level.getRows();
  result.tiles.resize(static_cast<size_t>(result.cols) * result.rows);

  if (cells.size() < result.tiles.size())
    return result;

  for (int row = 0; row < result.rows; row++) {
    for (int col = 0; col < result.cols; col++) {
      const char cell = cells[static_cast<size_t>(row) * result.cols + col];
      if (cell == '0' || cell == '\0')
        continue;

      const auto it = this->lookup.find(cell);
      if (it == this->lookup.end())
        continue;

      const std::vector<Subtexture> *tiles =
          this->pickTiles(it->second, level, cells, col, row);
      if (tiles == nullptr || tiles->empty())
        continue;

      const size_t pick = (static_cast<size_t>(col) * 73856093u ^
                           static_cast<size_t>(row) * 19349663u) %
                          tiles->size();

      result.tiles[static_cast<size_t>(row) * result.cols + col] =
          (*tiles)[pick];
    }
  }

  return result;
}
