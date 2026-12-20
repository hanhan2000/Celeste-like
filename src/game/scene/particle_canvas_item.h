#pragma once

#include "engine/render/canvas_item.h"

namespace celeste::render {
class Canvas2D;
}

namespace celeste::particle {
class ParticleManager;
}

namespace celeste::game {

class ParticleCanvasItem : public render::CanvasItem {
private:
  particle::ParticleManager &particles;

public:
  explicit ParticleCanvasItem(particle::ParticleManager &particles)
      : particles(particles) {}

  void draw(render::Canvas2D &canvas) override;
};

} // namespace celeste::game
