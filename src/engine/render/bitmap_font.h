#pragma once

#include "engine/asset/asset.h"
#include "engine/render/texture.h"

#include <memory>
#include <cstdint>
#include <string>
#include <unordered_map>

namespace celeste::render {

class BitmapFont : public asset::Asset {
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
  bool create(std::shared_ptr<Texture> texture, float lineHeight,
              std::unordered_map<uint32_t, Glyph> glyphs);

  const Glyph *getGlyph(uint32_t codepoint) const;

  float getLineHeight() const { return this->lineHeight; }
};

} // namespace celeste::render
