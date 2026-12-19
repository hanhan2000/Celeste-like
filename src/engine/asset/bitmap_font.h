#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"

#include <memory>
#include <cstdint>
#include <string>
#include <unordered_map>

class BitmapFont : public Asset {
public:
  static constexpr const char *TYPE_NAME = "font";

  struct Glyph {
    Subtexture subtexture;
    float advance = 0.0f;
  };

private:
  std::shared_ptr<Texture> texture;
  std::unordered_map<uint32_t, Glyph> glyphs;
  float lineHeight = 0.0f;

public:
  bool load(AssetManager &assetManager, const std::string &path) override;

  const Glyph *getGlyph(uint32_t codepoint) const;

  float getLineHeight() const { return this->lineHeight; }
};
