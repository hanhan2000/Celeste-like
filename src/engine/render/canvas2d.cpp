#include "engine/render/canvas2d.h"

#include "engine/asset/bitmap_font.h"
#include "engine/render/canvas_item.h"
#include "engine/render/renderer2d.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace celeste::render {

using namespace celeste::asset;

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

Canvas2D::Canvas2D(Renderer2D &renderer, float renderScale, bool pixelSnap,
                   const View2D &view)
    : renderer(renderer), pixelSnap(pixelSnap), view(view) {
  this->current.scaleX = renderScale;
  this->current.scaleY = renderScale;
  this->current.offsetX = -std::floor(view.position.getX()) * renderScale;
  this->current.offsetY = -std::floor(view.position.getY()) * renderScale;
}

void Canvas2D::beginItem(const CanvasItem &item) {
  this->itemStates.push_back(this->current);
  this->itemStackSizes.push_back(this->stack.size());

  if (item.isTopLevel()) {
    this->current.offsetX = 0.0f;
    this->current.offsetY = 0.0f;
  }

  if (!item.hasClipRect()) {
    this->renderer.disableScissor();
    return;
  }

  const ClipRect &clip = item.getClipRect();
  const float left = std::floor(this->toScreenX(clip.x));
  const float top = std::floor(this->toScreenY(clip.y));
  const float right = std::ceil(this->toScreenX(clip.x + clip.width));
  const float bottom = std::ceil(this->toScreenY(clip.y + clip.height));

  this->renderer.enableScissor(static_cast<int>(left), static_cast<int>(top),
                               static_cast<int>(right - left),
                               static_cast<int>(bottom - top));
}

void Canvas2D::endItem() {
  if (this->itemStates.empty())
    return;

  while (this->stack.size() > this->itemStackSizes.back())
    this->stack.pop_back();

  this->current = this->itemStates.back();
  this->itemStates.pop_back();
  this->itemStackSizes.pop_back();
}

void Canvas2D::push(float offsetX, float offsetY) {
  this->push(offsetX, offsetY, 1.0f, 1.0f);
}

void Canvas2D::push(float offsetX, float offsetY, float scaleX, float scaleY) {
  this->stack.push_back(this->current);

  this->current.offsetX += offsetX * this->current.scaleX;
  this->current.offsetY += offsetY * this->current.scaleY;
  this->current.scaleX *= scaleX;
  this->current.scaleY *= scaleY;
}

void Canvas2D::pop() {
  if (this->stack.empty())
    return;

  this->current = this->stack.back();
  this->stack.pop_back();
}

void Canvas2D::setAlpha(float alpha) { this->current.alpha = alpha; }

void Canvas2D::draw(const Texture &texture, float x, float y, float width,
                    float height, const Color &color, int depth) {
  if (this->pixelSnap) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.draw(texture.getHandle(), texture.getSampler(),
                      this->toScreenX(x), this->toScreenY(y),
                      width * this->current.scaleX,
                      height * this->current.scaleY, tint, depth);
}

void Canvas2D::draw(const Subtexture &subtexture, float x, float y,
                    const Color &color, int depth) {
  Texture *texture = subtexture.getTexture();

  if (texture == nullptr)
    return;

  const float texWidth = static_cast<float>(texture->getWidth());
  const float texHeight = static_cast<float>(texture->getHeight());

  this->drawRegion(
      *texture, x + subtexture.getOffsetX(), y + subtexture.getOffsetY(),
      subtexture.getWidth(), subtexture.getHeight(),
      subtexture.getX() / texWidth, subtexture.getY() / texHeight,
      (subtexture.getX() + subtexture.getWidth()) / texWidth,
      (subtexture.getY() + subtexture.getHeight()) / texHeight, color, depth);
}

void Canvas2D::drawRect(float x, float y, float width, float height,
                        const Color &color, int depth) {
  if (this->pixelSnap) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.drawRect(this->toScreenX(x), this->toScreenY(y),
                          width * this->current.scaleX,
                          height * this->current.scaleY, tint, depth);
}

void Canvas2D::drawTriangles(std::span<const Vertex2D> vertices, int depth) {
  if (vertices.empty() || vertices.size() % 3 != 0)
    return;

  std::vector<Vertex2D> transformed;
  transformed.reserve(vertices.size());

  for (const Vertex2D &vertex : vertices) {
    transformed.push_back(Vertex2D{
        {this->toScreenX(vertex.position.getX()),
         this->toScreenY(vertex.position.getY())},
        vertex.color.withAlpha(vertex.color.a * this->current.alpha)});
  }

  this->renderer.drawTriangles(transformed, depth);
}

void Canvas2D::drawString(const BitmapFont &font, const std::string &text,
                          float x, float y, const Color &color, int depth) {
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

void Canvas2D::drawRotated(const Subtexture &subtexture, float centerX,
                           float centerY, float angle, const Color &color,
                           int depth) {
  Texture *texture = subtexture.getTexture();
  if (texture == nullptr)
    return;

  const float texWidth = static_cast<float>(texture->getWidth());
  const float texHeight = static_cast<float>(texture->getHeight());
  const float uStart = subtexture.getX() / texWidth;
  const float vStart = subtexture.getY() / texHeight;
  const float uEnd = (subtexture.getX() + subtexture.getWidth()) / texWidth;
  const float vEnd = (subtexture.getY() + subtexture.getHeight()) / texHeight;
  const float width = subtexture.getWidth() * this->current.scaleX;
  const float height = subtexture.getHeight() * this->current.scaleY;
  const Color tint = color.withAlpha(color.a * this->current.alpha);
  const float imageCenterX = centerX + subtexture.getOffsetX() +
                             subtexture.getWidth() * 0.5f -
                             subtexture.getSourceWidth() * 0.5f;
  const float imageCenterY = centerY + subtexture.getOffsetY() +
                             subtexture.getHeight() * 0.5f -
                             subtexture.getSourceHeight() * 0.5f;
  this->renderer.drawRegionRotated(
      texture->getHandle(), texture->getSampler(),
      this->toScreenX(imageCenterX), this->toScreenY(imageCenterY), width,
      height, angle, uStart, vStart, uEnd, vEnd, tint, depth);
}

float Canvas2D::measureString(const BitmapFont &font,
                              const std::string &text) const {
  float width = 0.0f;
  std::size_t index = 0;

  while (index < text.size()) {
    const std::uint32_t codepoint = decodeUtf8(text, index);
    const BitmapFont::Glyph *glyph = font.getGlyph(codepoint);
    if (glyph == nullptr)
      continue;

    width += glyph->advance;
  }

  return width;
}

void Canvas2D::drawRegion(const Texture &texture, float x, float y, float width,
                          float height, float u0, float v0, float u1, float v1,
                          const Color &color, int depth) {
  if (this->pixelSnap) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.drawRegion(
      texture.getHandle(), texture.getSampler(), this->toScreenX(x),
      this->toScreenY(y), width * this->current.scaleX,
      height * this->current.scaleY, u0, v0, u1, v1, tint, depth);
}

void Canvas2D::drawLine(float x1, float y1, float x2, float y2, float width,
                        const Color &color, int depth) {
  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->renderer.drawLine(this->toScreenX(x1), this->toScreenY(y1),
                          this->toScreenX(x2), this->toScreenY(y2),
                          width * std::abs(this->current.scaleX), tint, depth);
}

} // namespace celeste::render
