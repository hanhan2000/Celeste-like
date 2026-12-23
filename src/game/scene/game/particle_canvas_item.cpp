#include "game/scene/game/particle_canvas_item.h"

#include "engine/particle/particle_manager.h"
#include "engine/render/canvas2d.h"

namespace celeste::game {

using namespace celeste::render;

void ParticleCanvasItem::draw(Canvas2D &canvas) {
  this->particles.draw(canvas);
}

} // namespace celeste::game
