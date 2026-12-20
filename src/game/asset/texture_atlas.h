#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

namespace celeste::game {

class TextureAtlas : public asset::Asset {
public:
  static constexpr const char *TYPE_NAME = "atlas";

private:
  std::shared_ptr<asset::Texture> texture;
  std::unordered_map<std::string, asset::Subtexture> frames;

public:
  TextureAtlas() = default;
  ~TextureAtlas() override = default;

  static std::string normalize(std::string_view name);

  bool create(std::shared_ptr<asset::Texture> texture,
              std::unordered_map<std::string, asset::Subtexture> frames);

  const asset::Subtexture *get(std::string_view name) const;
};

} // namespace celeste::game
