#pragma once

#include "engine/render/canvas_item.h"

class Canvas2D;
class ParticleManager;

class ParticleCanvasItem : public CanvasItem {
private:
  ParticleManager &particles;

public:
  explicit ParticleCanvasItem(ParticleManager &particles)
      : particles(particles) {}

  void draw(Canvas2D &canvas) override;
};
