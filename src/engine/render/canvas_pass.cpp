#include "engine/render/canvas_pass.h"

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/render_space.h"
#include "engine/render/render_target.h"
#include "engine/render/renderer2d.h"

#include <algorithm>
#include <vector>

void Canvas2DPass::execute(RenderContext &context) {
  if (context.target2D == nullptr)
    return;

  context.target2D->bind();
  this->renderer.begin(context.width, context.height);

  std::vector<CanvasItem *> items = context.space.getCanvasItems();
  std::stable_sort(items.begin(), items.end(),
                   [](const CanvasItem *a, const CanvasItem *b) {
                     if (a->getLayer() != b->getLayer())
                       return a->getLayer() < b->getLayer();
                     return a->getOrder() < b->getOrder();
                   });

  Canvas2D canvas(this->renderer, context.renderScale, context.pixelSnap,
                  context.space.getView2D());

  for (CanvasItem *item : items) {
    if (item == nullptr || !item->isVisible())
      continue;

    canvas.beginItem(*item);
    item->draw(canvas);
    canvas.endItem();
  }

  this->renderer.flush();
}
