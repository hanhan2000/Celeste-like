#pragma once

#include <vector>

namespace celeste::render {

class CanvasItem;

class CanvasSpace {
private:
  std::vector<CanvasItem *> items;

public:
  void add(CanvasItem *item);
  void remove(CanvasItem *item);

  const std::vector<CanvasItem *> &getItems() const {
    return this->items;
  }
};

} // namespace celeste::render
