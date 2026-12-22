#include "engine/render/canvas2d.h"

#include "engine/render/bitmap_font.h"
#include "engine/render/canvas_item.h"
#include "engine/render/canvas_material.h"
#include "engine/render/texture.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace celeste::render {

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

CanvasDrawCommand Canvas2D::makeCommand(TextureResourceId texture,
                                        std::uint32_t vertexOffset,
                                        std::uint32_t vertexCount,
                                        std::uint32_t indexOffset,
                                        std::uint32_t indexCount,
                                        int depth) const {
  return CanvasDrawCommand{
      .texture = texture,
      .vertexOffset = vertexOffset,
      .vertexCount = vertexCount,
      .indexOffset = indexOffset,
      .indexCount = indexCount,
      .blend = this->currentBlend,
      .layer = this->currentLayer,
      .depth = depth,
      .silhouette = this->currentSilhouette,
      .snapToRenderTarget = this->currentSnapToRenderTarget,
      .topLevel = this->currentTopLevel,
      .clipEnabled = this->currentClipEnabled,
      .clip = this->currentClip,
      .materialVertexPath = this->currentMaterialVertexPath,
      .materialFragmentPath = this->currentMaterialFragmentPath,
      .materialParams = this->currentMaterialParams,
  };
}

void Canvas2D::pushQuad(TextureResourceId texture, const CanvasVertex &v0,
                        const CanvasVertex &v1, const CanvasVertex &v2,
                        const CanvasVertex &v3, int depth) {
  const std::uint32_t baseVertex =
      static_cast<std::uint32_t>(this->list.vertices.size());
  this->list.vertices.push_back(v0);
  this->list.vertices.push_back(v1);
  this->list.vertices.push_back(v2);
  this->list.vertices.push_back(v3);

  const std::uint32_t baseIndex =
      static_cast<std::uint32_t>(this->list.indices.size());
  this->list.indices.insert(this->list.indices.end(),
                            {baseVertex + 0, baseVertex + 1, baseVertex + 2,
                             baseVertex + 0, baseVertex + 2, baseVertex + 3});

  this->list.commands.push_back(
      this->makeCommand(texture, baseVertex, 4, baseIndex, 6, depth));
}

void Canvas2D::beginItem(const CanvasItem &item) {
  this->itemStates.push_back(this->current);
  this->itemStackSizes.push_back(this->stack.size());

  this->currentBlend = item.getBlendMode();
  this->currentLayer = item.getLayer();
  this->currentTopLevel = item.isTopLevel();
  this->currentClipEnabled = item.hasClipRect();
  this->currentClip =
      this->currentClipEnabled ? item.getClipRect() : ClipRect{};
  this->currentSilhouette = false;
  this->currentSnapToRenderTarget = item.isSnapToRenderTarget();
  this->currentMaterialVertexPath.clear();
  this->currentMaterialFragmentPath.clear();
  this->currentMaterialParams.fill(0.0f);

  const CanvasMaterial *material = item.getMaterial();
  if (material != nullptr) {
    this->currentMaterialVertexPath = material->getVertexPath();
    this->currentMaterialFragmentPath = material->getFragmentPath();
    this->currentMaterialParams = item.getMaterialParams();
  }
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
  if (this->pixelSnap && !this->currentSnapToRenderTarget) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  const float left = this->toCanvasX(x);
  const float top = this->toCanvasY(y);
  const float w = width * this->current.scaleX;
  const float h = height * this->current.scaleY;

  this->pushQuad(texture.getRenderResourceId(),
                 {{left, top}, 0.0f, 0.0f, tint},
                 {{left + w, top}, 1.0f, 0.0f, tint},
                 {{left + w, top + h}, 1.0f, 1.0f, tint},
                 {{left, top + h}, 0.0f, 1.0f, tint}, depth);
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
  if (this->pixelSnap && !this->currentSnapToRenderTarget) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  const float left = this->toCanvasX(x);
  const float top = this->toCanvasY(y);
  const float w = width * this->current.scaleX;
  const float h = height * this->current.scaleY;

  this->pushQuad(TextureResourceId{},
                 {{left, top}, 0.0f, 0.0f, tint},
                 {{left + w, top}, 1.0f, 0.0f, tint},
                 {{left + w, top + h}, 1.0f, 1.0f, tint},
                 {{left, top + h}, 0.0f, 1.0f, tint}, depth);
}

void Canvas2D::drawTriangles(std::span<const Vertex2D> vertices, int depth) {
  if (vertices.empty() || vertices.size() % 3 != 0)
    return;

  const std::uint32_t baseVertex =
      static_cast<std::uint32_t>(this->list.vertices.size());
  for (const Vertex2D &vertex : vertices) {
    const Color tint =
        vertex.color.withAlpha(vertex.color.a * this->current.alpha);
    this->list.vertices.push_back(
        {{this->toCanvasX(vertex.position.getX()),
          this->toCanvasY(vertex.position.getY())},
         0.0f, 0.0f, tint});
  }

  const std::uint32_t baseIndex =
      static_cast<std::uint32_t>(this->list.indices.size());
  for (std::size_t i = 0; i < vertices.size(); ++i)
    this->list.indices.push_back(baseVertex + static_cast<std::uint32_t>(i));

  this->list.commands.push_back(this->makeCommand(
      TextureResourceId{}, baseVertex,
      static_cast<std::uint32_t>(vertices.size()), baseIndex,
      static_cast<std::uint32_t>(vertices.size()), depth));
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
  const float screenCenterX = this->toCanvasX(imageCenterX);
  const float screenCenterY = this->toCanvasY(imageCenterY);

  const float halfWidth = width * 0.5f;
  const float halfHeight = height * 0.5f;
  const float cosine = std::cos(angle);
  const float sine = std::sin(angle);
  const float xs[4] = {-halfWidth, halfWidth, halfWidth, -halfWidth};
  const float ys[4] = {-halfHeight, -halfHeight, halfHeight, halfHeight};
  const float us[4] = {uStart, uEnd, uEnd, uStart};
  const float vs[4] = {vStart, vStart, vEnd, vEnd};

  CanvasVertex vertices[4];
  for (int i = 0; i < 4; ++i) {
    vertices[i].position = {
        screenCenterX + xs[i] * cosine - ys[i] * sine,
        screenCenterY + xs[i] * sine + ys[i] * cosine};
    vertices[i].u = us[i];
    vertices[i].v = vs[i];
    vertices[i].color = tint;
  }

  this->pushQuad(texture->getRenderResourceId(), vertices[0], vertices[1],
                 vertices[2], vertices[3], depth);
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
  if (this->pixelSnap && !this->currentSnapToRenderTarget) {
    x = std::floor(x);
    y = std::floor(y);
  }

  const Color tint = color.withAlpha(color.a * this->current.alpha);

  const float left = this->toCanvasX(x);
  const float top = this->toCanvasY(y);
  const float w = width * this->current.scaleX;
  const float h = height * this->current.scaleY;

  this->pushQuad(texture.getRenderResourceId(),
                 {{left, top}, u0, v0, tint},
                 {{left + w, top}, u1, v0, tint},
                 {{left + w, top + h}, u1, v1, tint},
                 {{left, top + h}, u0, v1, tint}, depth);
}

void Canvas2D::drawLine(float x1, float y1, float x2, float y2, float width,
                        const Color &color, int depth) {
  const float p1x = this->toCanvasX(x1);
  const float p1y = this->toCanvasY(y1);
  const float p2x = this->toCanvasX(x2);
  const float p2y = this->toCanvasY(y2);

  const float dx = p2x - p1x;
  const float dy = p2y - p1y;
  const float length = std::sqrt(dx * dx + dy * dy);
  const float scaledWidth = width * std::abs(this->current.scaleX);
  if (length <= 0.0f || scaledWidth <= 0.0f)
    return;

  const float normalX = -dy / length * scaledWidth * 0.5f;
  const float normalY = dx / length * scaledWidth * 0.5f;
  const Color tint = color.withAlpha(color.a * this->current.alpha);

  this->pushQuad(TextureResourceId{},
                 {{p1x + normalX, p1y + normalY}, 0.0f, 0.0f, tint},
                 {{p2x + normalX, p2y + normalY}, 0.0f, 0.0f, tint},
                 {{p2x - normalX, p2y - normalY}, 0.0f, 0.0f, tint},
                 {{p1x - normalX, p1y - normalY}, 0.0f, 0.0f, tint}, depth);
}

} // namespace celeste::render
