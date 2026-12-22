#pragma once

#include "engine/asset/asset.h"
#include "engine/render/texture.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::game {

struct TextboxStyleData {
  std::shared_ptr<render::Texture> texture;
  float frameWidth = 0.0f;
  float frameHeight = 0.0f;
  float offsetX = 0.0f;
  float offsetY = 0.0f;
};

class TextboxAsset : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "textbox";

  void set(std::unordered_map<std::string, TextboxStyleData> styles) {
    this->styles = std::move(styles);
  }

  const TextboxStyleData *getStyle(const std::string &id) const {
    const auto it = this->styles.find(id);
    if (it == this->styles.end())
      return nullptr;

    return &it->second;
  }

private:
  std::unordered_map<std::string, TextboxStyleData> styles;
};

} // namespace celeste::game
