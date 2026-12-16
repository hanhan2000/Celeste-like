#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"

#include <string>
#include <string_view>
#include <unordered_map>

class SpriteAtlas {
private:
  std::unordered_map<std::string, Subtexture> frames;

  static std::string normalize(std::string_view name);

public:
  bool load(AssetManager &assetManager, const std::string &indexPath);

  const Subtexture *get(std::string_view name) const;
};
