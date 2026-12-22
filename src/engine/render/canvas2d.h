#pragma once

#include "engine/render/canvas_display_list.h"
#include "engine/render/render_view.h"
#include "engine/render/vertex2d.h"

#include <span>
#include <string>
#include <vector>

namespace celeste::render {

class CanvasItem;
class BitmapFont;
class Texture;
class Subtexture;

class Canvas2D {
private:
  struct State {
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float alpha = 1.0f;
  };

  CanvasDisplayList &list;
  View2D view;
  bool pixelSnap = false;

  State current;
  std::vector<State> stack;

  std::vector<State> itemStates;
  std::vector<std::size_t> itemStackSizes;

  BlendMode currentBlend = BlendMode::Alpha;
  int currentLayer = 0;
  bool currentTopLevel = false;
  bool currentClipEnabled = false;
  ClipRect currentClip;
  bool currentSilhouette = false;
  bool currentSnapToRenderTarget = false;
  std::string currentMaterialVertexPath;
  std::string currentMaterialFragmentPath;
  std::array<float, 4> currentMaterialParams{};

  float toCanvasX(float x) const {
    return x * this->current.scaleX + this->current.offsetX;
  }

  float toCanvasY(float y) const {
    return y * this->current.scaleY + this->current.offsetY;
  }

  CanvasDrawCommand makeCommand(TextureResourceId texture,
                                std::uint32_t vertexOffset,
                                std::uint32_t vertexCount,
                                std::uint32_t indexOffset,
                                std::uint32_t indexCount, int depth) const;

  void pushQuad(TextureResourceId texture, const CanvasVertex &v0,
                const CanvasVertex &v1, const CanvasVertex &v2,
                const CanvasVertex &v3, int depth);

public:
  Canvas2D(CanvasDisplayList &list, const View2D &view, bool pixelSnap)
      : list(list), view(view), pixelSnap(pixelSnap) {}

  Canvas2D(const Canvas2D &) = delete;
  Canvas2D &operator=(const Canvas2D &) = delete;

  void beginItem(const CanvasItem &item);
  void endItem();

  const View2D &getView() const { return this->view; }

  void setBlendMode(BlendMode blendMode) {
    this->currentBlend = blendMode;
  }

  void push(float offsetX, float offsetY);
  void push(float offsetX, float offsetY, float scaleX, float scaleY);
  void pop();

  void setAlpha(float alpha);

  void setSilhouette(bool silhouette) {
    this->currentSilhouette = silhouette;
  }

  void draw(const Texture &texture, float x, float y, float width,
            float height, const Color &color = Color::WHITE, int depth = 0);

  void draw(const Subtexture &subtexture, float x, float y,
            const Color &color = Color::WHITE, int depth = 0);

  void drawRect(float x, float y, float width, float height,
                const Color &color = Color::WHITE, int depth = 0);

  void drawTriangles(std::span<const Vertex2D> vertices, int depth = 0);

  void drawString(const BitmapFont &font, const std::string &text,
                  float x, float y, const Color &color = Color::WHITE,
                  int depth = 0);

  void drawRotated(const Subtexture &subtexture, float centerX,
                   float centerY, float angle,
                   const Color &color = Color::WHITE, int depth = 0);

  float measureString(const BitmapFont &font,
                      const std::string &text) const;

  void drawRegion(const Texture &texture, float x, float y, float width,
                  float height, float u0, float v0, float u1, float v1,
                  const Color &color = Color::WHITE, int depth = 0);

  void drawLine(float x1, float y1, float x2, float y2, float width,
                const Color &color = Color::WHITE, int depth = 0);
};

} // namespace celeste::render
