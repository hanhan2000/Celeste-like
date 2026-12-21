#pragma once

#include "engine/asset/texture.h"
#include "engine/render/color.h"
#include "engine/render/render_view.h"
#include "engine/render/vertex2d.h"

#include <span>
#include <string>
#include <vector>

namespace celeste::asset {
class BitmapFont;
}

namespace celeste::render {

class Renderer2D;
class CanvasItem;

class Canvas2D {
private:
  Renderer2D &renderer;

  struct State {
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float alpha = 1.0f;
  };

  State current;
  std::vector<State> stack;

  std::vector<State> itemStates;
  std::vector<std::size_t> itemStackSizes;

  bool pixelSnap = false;
  View2D view;

  float toScreenX(float x) const {
    return x * this->current.scaleX + this->current.offsetX;
  }

  float toScreenY(float y) const {
    return y * this->current.scaleY + this->current.offsetY;
  }

public:
  Canvas2D(Renderer2D &renderer, float renderScale, bool pixelSnap,
           const View2D &view);

  Canvas2D(const Canvas2D &) = delete;
  Canvas2D &operator=(const Canvas2D &) = delete;

  void beginItem(const CanvasItem &item);
  void endItem();

  const View2D &getView() const { return this->view; }

  void push(float offsetX, float offsetY);
  void push(float offsetX, float offsetY, float scaleX, float scaleY);
  void pop();

  void setAlpha(float alpha);

  void draw(const asset::Texture &texture, float x, float y, float width,
            float height, const Color &color = Color::WHITE, int depth = 0);

  void draw(const asset::Subtexture &subtexture, float x, float y,
            const Color &color = Color::WHITE, int depth = 0);

  void drawRect(float x, float y, float width, float height,
                const Color &color = Color::WHITE, int depth = 0);

  void drawTriangles(std::span<const Vertex2D> vertices, int depth = 0);

  void drawString(const asset::BitmapFont &font, const std::string &text,
                  float x, float y, const Color &color = Color::WHITE,
                  int depth = 0);

  void drawRotated(const asset::Subtexture &subtexture, float centerX,
                   float centerY, float angle,
                   const Color &color = Color::WHITE, int depth = 0);

  float measureString(const asset::BitmapFont &font,
                      const std::string &text) const;

  void drawRegion(const asset::Texture &texture, float x, float y, float width,
                  float height, float u0, float v0, float u1, float v1,
                  const Color &color = Color::WHITE, int depth = 0);

  void drawLine(float x1, float y1, float x2, float y2, float width,
                const Color &color = Color::WHITE, int depth = 0);
};

} // namespace celeste::render
