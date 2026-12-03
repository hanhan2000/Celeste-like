#include "paint.h"

#include "renderer.h"

void Paint::push(float offsetX, float offsetY) {
  this->stack.push_back(this->current);

  this->current.offsetX = offsetX;
  this->current.offsetY = offsetY;
}

void Paint::push(float offsetX, float offsetY, float scaleX, float scaleY) {
  this->stack.push_back(this->current);

  this->current.offsetX = offsetX;
  this->current.offsetY = offsetY;
  this->current.scaleX = scaleX;
  this->current.scaleY = scaleY;
}

void Paint::pop() {
  if (this->stack.empty())
    return;

  this->current = this->stack.back();
  this->stack.pop_back();
}

void Paint::setAlpah(float alpha) { this->current.alpha = alpha; }

void Paint::draw(const unsigned int texture, float x, float y, float width,
                 float height) {
  this->renderer.draw(texture, x, y, width, height);
}

void Paint::drawRect(float x, float y, float width, float height, float r,
                     float g, float b, float a) {
  this->renderer.drawRect(x, y, width, height, r, g, b, a);
}

void Paint::drawString(const std::string &text, float x, float y) {
  // 暂无实现
}
