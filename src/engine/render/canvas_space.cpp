#include "engine/render/canvas_space.h"

#include <algorithm>

namespace celeste::render {

void CanvasSpace::add(CanvasItem *item) {
  if (item == nullptr)
    return;

  if (std::find(this->items.begin(), this->items.end(), item) !=
      this->items.end())
    return;

  this->items.push_back(item);
}

void CanvasSpace::remove(CanvasItem *item) {
  this->items.erase(std::remove(this->items.begin(), this->items.end(), item),
                    this->items.end());
}

} // namespace celeste::render
