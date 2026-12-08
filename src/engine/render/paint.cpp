#include "paint.h"

#include "renderer.h"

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
                 float height, float r, float g, float b, float a) {
  this->renderer.draw(texture, this->toScreenX(x), this->toScreenY(y),
                      width * this->current.scaleX,
                      height * this->current.scaleY, r, g, b,
                      a * this->current.alpha);
}

void Paint::drawRect(float x, float y, float width, float height, float r,
                     float g, float b, float a) {
  this->draw(0, x, y, width, height, r, g, b, a);
}

void Paint::drawString(const std::string &text, float x, float y) {
  // 暂无实现
}

void Paint::drawRegion(unsigned int texture, float x, float y, float width,
                       float height, float u0, float v0, float u1, float v1,
                       float r, float g, float b, float a) {
  this->renderer.drawRegion(texture, this->toScreenX(x), this->toScreenY(y),
                            width * this->current.scaleX,
                            height * this->current.scaleY, u0, v0, u1, v1, r, g,
                            b, a * this->current.alpha);
}
