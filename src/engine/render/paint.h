/**
 * 画笔
 */

#pragma once

#include "engine/asset/texture.h"
#include "engine/core/viewport.h"

#include <string>
#include <vector>

class Texture;
class Renderer;

class Paint {
private:
  Renderer &renderer;

  struct State {
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float alpha = 1.0f;
  };

  State current;

  std::vector<State> stack;

  bool pixelSnap = false;

  float toScreenX(float x) const {
    return x * this->current.scaleX + this->current.offsetX;
  }

  float toScreenY(float y) const {
    return y * this->current.scaleY + this->current.offsetY;
  }

public:
  explicit Paint(Renderer &renderer, const Viewport &viewport);

  Paint(const Paint &) = delete;
  Paint &operator=(const Paint &) = delete;

  void push(float offsetX, float offsetY);

  void push(float offsetX, float offsetY, float scaleX, float scaleY);

  void pop();

  void setAlpah(float alpha);

  void draw(unsigned const int texture, float x, float y, float width,
            float height, float r = 1.0f, float g = 1.0f, float b = 1.0f,
            float a = 1.0f, int depth = 0);

  void draw(const Subtexture &subtexture, float x, float y, float r = 1.0f,
            float g = 1.0f, float b = 1.0f, float a = 1.0f, int depth = 0);

  void drawRect(float x, float y, float width, float height, float r = 1.0f,
                float g = 1.0f, float b = 1.0f, float a = 1.0f, int depth = 0);

  void drawString(const std::string &text, float x, float y, int depth = 0);

  void drawRegion(unsigned int texture, float x, float y, float width,
                  float height, float u0, float v0, float u1, float v1,
                  float r = 1.0f, float g = 1.0f, float b = 1.0f,
                  float a = 1.0f, int depth = 0);

  void drawLine(float x1, float y1, float x2, float y2, float width,
                float r = 1.0f, float g = 1.0f, float b = 1.0f, float a = 1.0f,
                int depth = 0);
};
