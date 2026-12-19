#pragma once

#include "engine/render/canvas_item.h"

class ScreenFade : public CanvasItem {
private:
  float width = 0.0f;
  float height = 0.0f;

  float alpha = 0.0f;
  float fromAlpha = 0.0f;
  float targetAlpha = 0.0f;

  float duration = 0.0f;
  float elapsed = 0.0f;
  bool running = false;

public:
  ScreenFade(float width, float height);

  void snapTo(float alpha);
  void fadeTo(float alpha, float seconds);

  bool isRunning() const { return this->running; }
  float getAlpha() const { return this->alpha; }

  void update(float dt);
  void draw(Canvas2D &canvas) override;
};
