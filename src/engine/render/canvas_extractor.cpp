#include "engine/render/canvas_extractor.h"

#include "engine/render/canvas2d.h"

#include <algorithm>
#include <vector>

namespace celeste::render {

void extractCanvasSpace(const CanvasSpace &space, const View2D &view,
                        bool pixelSnap, CanvasDisplayList &out) {
  std::vector<CanvasItem *> items = space.getItems();
  std::stable_sort(items.begin(), items.end(),
                   [](const CanvasItem *a, const CanvasItem *b) {
                     if (a->getLayer() != b->getLayer())
                       return a->getLayer() < b->getLayer();
                     return a->getOrder() < b->getOrder();
                   });

  Canvas2D canvas(out, view, pixelSnap);
  for (CanvasItem *item : items) {
    if (item == nullptr || !item->isVisible())
      continue;

    canvas.beginItem(*item);
    item->draw(canvas);
    canvas.endItem();
  }
}

} // namespace celeste::render
