#include "game/asset/map_asset.h"

#include <utility>

namespace celeste::game {

bool MapAsset::create(std::vector<LevelAsset> levels,
                      std::vector<StyleLayerData> styleBackgrounds,
                      std::vector<StyleLayerData> styleForegrounds) {
  if (levels.empty())
    return false;

  this->levels = std::move(levels);
  this->styleBackgrounds = std::move(styleBackgrounds);
  this->styleForegrounds = std::move(styleForegrounds);
  return true;
}

} // namespace celeste::game
