#include "engine/render/bitmap_font.h"

#include <utility>

namespace celeste::render {

bool BitmapFont::create(std::shared_ptr<Texture> texture, float lineHeight,
                        std::unordered_map<uint32_t, Glyph> glyphs) {
  if (texture == nullptr)
    return false;

  this->texture = std::move(texture);
  this->glyphs = std::move(glyphs);
  this->lineHeight = lineHeight;
  return true;
}

const BitmapFont::Glyph *BitmapFont::getGlyph(uint32_t codepoint) const {
  const auto it = this->glyphs.find(codepoint);
  if (it == this->glyphs.end())
    return nullptr;

  return &it->second;
}

} // namespace celeste::render
