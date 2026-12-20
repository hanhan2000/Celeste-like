#pragma once

#include "engine/asset/asset.h"
#include "game/asset/level_asset.h"

#include <string>
#include <vector>

namespace celeste::game {

struct StyleLayerData {
  std::string texture;

  float x = 0.0f;
  float y = 0.0f;
  float scrollX = 0.0f;
  float scrollY = 0.0f;
  float alpha = 1.0f;

  bool loopX = false;
  bool loopY = false;
};

class MapAsset : public asset::Asset {
private:
  std::string package;

  std::vector<LevelAsset> levels;

  std::vector<StyleLayerData> styleBackgrounds;
  std::vector<StyleLayerData> styleForegrounds;

public:
  static constexpr const char *TYPE_NAME = "map";

  bool create(std::vector<LevelAsset> levels,
              std::vector<StyleLayerData> styleBackgrounds,
              std::vector<StyleLayerData> styleForegrounds);

  const std::vector<LevelAsset> &getLevels() const { return this->levels; }

  const std::vector<StyleLayerData> &getStyleBackgrounds() const {
    return this->styleBackgrounds;
  }

  const std::vector<StyleLayerData> &getStyleForegrounds() const {
    return this->styleForegrounds;
  }
};

} // namespace celeste::game
