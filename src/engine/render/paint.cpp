#include "paint.h"

#include "engine/asset/bitmap_font.h"
#include "engine/asset/texture.h"
#include "engine/core/viewport.h"
#include "renderer.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace {

std::uint32_t decodeUtf8(const std::string &text, std::size_t &index) {
  const unsigned char first = static_cast<unsigned char>(text[index++]);

  if (first < 0x80)
    return first;

  int continuation = 0;
  std::uint32_t codepoint = 0;

  if ((first & 0xE0) == 0xC0) {
    continuation = 1;
    codepoint = first & 0x1F;
  } else if ((first & 0xF0) == 0xE0) {
    continuation = 2;
    codepoint = first & 0x0F;
  } else if ((first & 0xF8) == 0xF0) {
    continuation = 3;
    codepoint = first & 0x07;
  } else {
    return 0xFFFD;
  }

  for (int i = 0; i < continuation && index < text.size(); i++) {
    const unsigned char next = static_cast<unsigned char>(text[index++]);
    if ((next & 0xC0) != 0x80)
      return 0xFFFD;

    codepoint = (codepoint << 6) | (next & 0x3F);
  }

  return codepoint;
}

} // namespace

Paint::Paint(Renderer &renderer, const Viewport &viewport)
    : renderer(renderer) {
  this->current.scaleX = viewport.getRenderScale();
  this->current.scaleY = viewport.getRenderScale();

  this->pixelSnap = viewport.getConfig().pixelSnap;

  const ViewportConfig config = viewport.getConfig();
}

void Paint::push(float offsetX, float offsetY) {
  this->push(offsetX, offsetY, 1.0f, 1.0f);
}

void Paint::push(float offsetX, float offsetY, float scaleX, float scaleY) {
  this->stack.push_back(this->current);

  this->current.offsetX += offsetX * this->current.scaleX;
  this->current.offsetY += offsetY * this->current.scaleY;
  this->current.scaleX *= scaleX;
  this->current.scaleY *= scaleY;
}

void Paint::pop() {
  if (this->stack.empty())
    return;

  this->current = this->stack.back();
  this->stack.pop_back();
}

void Paint::setAlpah(float alpha) { this->current.alpha = alpha; }

void Paint::draw(const unsigned int texture, float x, float y, float width,
                 float height, const Color &color, int depth) {
  if (this->pixelSnap) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.draw(texture, this->toScreenX(x), this->toScreenY(y),
                      width * this->current.scaleX,
                      height * this->current.scaleY, tint, depth);
}

void Paint::draw(const Subtexture &subtexture, float x, float y,
                 const Color &color, int depth) {
  Texture *texture = subtexture.getTexture();

  if (texture == nullptr)
    return;

  const float texWidth = static_cast<float>(texture->getWidth());
  const float texHeight = static_cast<float>(texture->getHeight());

  this->drawRegion(texture->getId(), x + subtexture.getOffsetX(),
                   y + subtexture.getOffsetY(), subtexture.getWidth(),
                   subtexture.getHeight(), subtexture.getX() / texWidth,
                   subtexture.getY() / texHeight,
                   (subtexture.getX() + subtexture.getWidth()) / texWidth,
                   (subtexture.getY() + subtexture.getHeight()) / texHeight,
                   color, depth);
}

void Paint::drawRect(float x, float y, float width, float height,
                     const Color &color, int depth) {
  this->draw(0, x, y, width, height, color, depth);
}

void Paint::drawString(const BitmapFont &font, const std::string &text, float x,
                       float y, const Color &color, int depth) {
  float penX = x;
  std::size_t index = 0;

  while (index < text.size()) {
    const std::uint32_t codepoint = decodeUtf8(text, index);
    const BitmapFont::Glyph *glyph = font.getGlyph(codepoint);
    if (glyph == nullptr)
      continue;

    this->draw(glyph->subtexture, penX, y, color, depth);
    penX += glyph->advance;
  }
}

void Paint::drawRegion(unsigned int texture, float x, float y, float width,
                       float height, float u0, float v0, float u1, float v1,
                       const Color &color, int depth) {
  if (this->pixelSnap) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.drawRegion(texture, this->toScreenX(x), this->toScreenY(y),
                            width * this->current.scaleX,
                            height * this->current.scaleY, u0, v0, u1, v1, tint,
                            depth);
}

void Paint::drawLine(float x1, float y1, float x2, float y2, float width,
                     const Color &color, int depth) {
  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.drawLine(this->toScreenX(x1), this->toScreenY(y1),
                          this->toScreenX(x2), this->toScreenY(y2),
                          width * std::abs(this->current.scaleX), tint, depth);
}
