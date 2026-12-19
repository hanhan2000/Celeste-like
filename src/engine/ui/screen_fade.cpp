#include "engine/ui/screen_fade.h"

#include "engine/render/canvas2d.h"

#include <algorithm>

ScreenFade::ScreenFade(float width, float height)
    : width(width), height(height) {
  this->setTopLevel(true);
}

void ScreenFade::snapTo(float alpha) {
  this->alpha = std::clamp(alpha, 0.0f, 1.0f);
  this->fromAlpha = this->alpha;
  this->targetAlpha = this->alpha;
  this->duration = 0.0f;
  this->elapsed = 0.0f;
  this->running = false;
}

void ScreenFade::fadeTo(float alpha, float seconds) {
  if (seconds <= 0.0f) {
    this->snapTo(alpha);
    return;
  }

  this->fromAlpha = this->alpha;
  this->targetAlpha = std::clamp(alpha, 0.0f, 1.0f);
  this->duration = seconds;
  this->elapsed = 0.0f;
  this->running = true;
}

void ScreenFade::update(float dt) {
  if (!this->running)
    return;

  this->elapsed += dt;
  const float progress = std::min(1.0f, this->elapsed / this->duration);
  this->alpha =
      this->fromAlpha + (this->targetAlpha - this->fromAlpha) * progress;

  if (progress >= 1.0f) {
    this->alpha = this->targetAlpha;
    this->running = false;
  }
}

void ScreenFade::draw(Canvas2D &canvas) {
  if (this->alpha <= 0.0f)
    return;

  canvas.drawRect(0.0f, 0.0f, this->width, this->height,
                  Color::fromHex(0x000000, this->alpha), 0);
}
