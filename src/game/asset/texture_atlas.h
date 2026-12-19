#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

class TextureAtlas : public Asset {
public:
  static constexpr const char *TYPE_NAME = "atlas";

private:
  std::shared_ptr<Texture> texture;
  std::unordered_map<std::string, Subtexture> frames;

public:
  TextureAtlas() = default;
  ~TextureAtlas() override = default;

  static std::string normalize(std::string_view name);

  bool load(AssetManager &assetManager, const std::string &indexPath) override;

  const Subtexture *get(std::string_view name) const;
};
