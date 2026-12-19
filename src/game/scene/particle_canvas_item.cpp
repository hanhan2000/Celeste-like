#include "game/scene/particle_canvas_item.h"

#include "engine/particle/particle_manager.h"
#include "engine/render/canvas2d.h"

void ParticleCanvasItem::draw(Canvas2D &canvas) {
  this->particles.draw(canvas);
}
