#pragma once

#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/render/texture.h"

#include <string>

namespace celeste::game {

inline constexpr int UI_DEPTH = 0;

inline void drawSubtextureCentered(render::Canvas2D &canvas,
                                   const render::Subtexture &subtexture,
                                   float centerX, float centerY,
                                   const render::Color &color) {
  canvas.draw(subtexture, centerX - subtexture.getSourceWidth() * 0.5f,
              centerY - subtexture.getSourceHeight() * 0.5f, color, UI_DEPTH);
}

inline void drawTextTopCentered(render::Canvas2D &canvas,
                                const render::BitmapFont &font,
                                const std::string &text, float centerX,
                                float topY, float scale,
                                const render::Color &color) {
  const float width = canvas.measureString(font, text) * scale;
  canvas.push(centerX - width * 0.5f, topY, scale, scale);
  canvas.drawString(font, text, 0.0f, 0.0f, color, UI_DEPTH);
  canvas.pop();
}

inline void drawTextBottomCentered(render::Canvas2D &canvas,
                                   const render::BitmapFont &font,
                                   const std::string &text, float centerX,
                                   float bottomY, float scale,
                                   const render::Color &color) {
  const float width = canvas.measureString(font, text) * scale;
  canvas.push(centerX - width * 0.5f,
              bottomY - font.getLineHeight() * scale, scale, scale);
  canvas.drawString(font, text, 0.0f, 0.0f, color, UI_DEPTH);
  canvas.pop();
}

inline void drawTextCentered(render::Canvas2D &canvas,
                             const render::BitmapFont &font,
                             const std::string &text, float centerX,
                             float centerY, float scale,
                             const render::Color &color) {
  drawTextBottomCentered(canvas, font, text, centerX,
                         centerY + font.getLineHeight() * scale * 0.5f, scale,
                         color);
}

inline void drawTextLeftCentered(render::Canvas2D &canvas,
                                 const render::BitmapFont &font,
                                 const std::string &text, float leftX,
                                 float centerY, float scale,
                                 const render::Color &color) {
  canvas.push(leftX, centerY - font.getLineHeight() * scale * 0.5f, scale,
              scale);
  canvas.drawString(font, text, 0.0f, 0.0f, color, UI_DEPTH);
  canvas.pop();
}

inline void drawTextRightCentered(render::Canvas2D &canvas,
                                  const render::BitmapFont &font,
                                  const std::string &text, float rightX,
                                  float centerY, float scale,
                                  const render::Color &color) {
  const float width = canvas.measureString(font, text) * scale;
  canvas.push(rightX - width, centerY - font.getLineHeight() * scale * 0.5f,
              scale, scale);
  canvas.drawString(font, text, 0.0f, 0.0f, color, UI_DEPTH);
  canvas.pop();
}

} // namespace celeste::game
