#include "engine/render/canvas_item.h"

#include "engine/render/render_space.h"

namespace celeste::render {

CanvasItem::~CanvasItem() { this->detach(); }

void CanvasItem::attach(RenderSpace &space) {
  if (this->space == &space)
    return;

  this->detach();
  this->space = &space;
  space.addCanvasItem(this);
}

void CanvasItem::detach() {
  if (this->space == nullptr)
    return;

  this->space->removeCanvasItem(this);
  this->space = nullptr;
}

} // namespace celeste::render
