#pragma once

#include "engine/asset/asset.h"
#include "game/asset/level_asset.h"

#include <optional>
#include <string>
#include <vector>

namespace celeste::game {

struct BackdropFadeSegment {
  float positionFrom = 0.0f;
  float positionTo = 0.0f;
  float from = 1.0f;
  float to = 1.0f;
};

struct BackdropSettings {
  std::string onlyIfFlag;
  std::string onlyIfNotFlag;
  std::string alsoIfFlag;
  std::optional<bool> dreaming;
  std::optional<std::vector<std::string>> onlyIn;
  std::optional<std::vector<std::string>> excludeFrom;
  bool instantIn = true;
  bool instantOut = false;
  std::vector<BackdropFadeSegment> fadeX;
};

enum class StyleLayerType {
  Parallax,
  Snow,
};

struct StyleLayerData {
  StyleLayerType type = StyleLayerType::Parallax;

  std::string texture;

  float x = 0.0f;
  float y = 0.0f;
  float scrollX = 0.0f;
  float scrollY = 0.0f;
  float alpha = 1.0f;
  std::string blendMode;
  float speedX = 0.0f;
  float speedY = 0.0f;

  bool loopX = false;
  bool loopY = false;

  BackdropSettings settings;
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
