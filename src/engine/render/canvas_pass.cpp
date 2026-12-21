#include "engine/render/canvas_pass.h"

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/render_space.h"
#include "engine/render/render_target.h"
#include "engine/render/render_view.h"
#include "engine/render/renderer2d.h"
#include "engine/render/viewport.h"
#include "engine/rhi/command_list.h"

#include <algorithm>
#include <vector>

namespace celeste::render {

void drawCanvasSpace(Renderer2D &renderer, RenderSpace &space,
                     RenderTarget &target, rhi::CommandList &commandList,
                     const View2D &view, float renderScale, bool pixelSnap) {
  renderer.begin(commandList, target.getWidth(), target.getHeight());

  std::vector<CanvasItem *> items = space.getCanvasItems();
  std::stable_sort(items.begin(), items.end(),
                   [](const CanvasItem *a, const CanvasItem *b) {
                     if (a->getLayer() != b->getLayer())
                       return a->getLayer() < b->getLayer();
                     return a->getOrder() < b->getOrder();
                   });

  Canvas2D canvas(renderer, renderScale, pixelSnap, view);
  int currentLayer = 0;
  bool hasLayer = false;

  for (CanvasItem *item : items) {
    if (item == nullptr || !item->isVisible())
      continue;

    if (hasLayer && item->getLayer() != currentLayer)
      renderer.flush();

    currentLayer = item->getLayer();
    hasLayer = true;

    renderer.setBlendMode(item->getBlendMode());

    canvas.beginItem(*item);
    item->draw(canvas);
    canvas.endItem();
  }

  renderer.flush();
}

void Canvas2DPass::execute(RenderContext &context) {
  if (context.viewport == nullptr)
    return;

  rhi::ClearDesc clear;
  clear.color = true;
  clear.r = 0.0f;
  clear.g = 0.0f;
  clear.b = 0.0f;
  clear.a = 0.0f;
  context.commandList.beginRenderTarget(this->target.getHandle(), clear);

  const float renderScale = static_cast<float>(this->target.getWidth()) /
                            static_cast<float>(context.viewport->width);

  drawCanvasSpace(this->renderer, context.space, this->target,
                  context.commandList, context.views.view2D, renderScale,
                  context.viewport->pixelSnap);

  context.commandList.endRenderTarget();
}

} // namespace celeste::render
