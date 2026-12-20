#include "engine/render/overlay_pass.h"

#include "engine/render/canvas_pass.h"
#include "engine/render/render_space.h"
#include "engine/render/render_target.h"
#include "engine/render/render_view.h"
#include "engine/render/renderer2d.h"
#include "engine/render/viewport.h"
#include "engine/rhi/command_list.h"

namespace celeste::render {

void OverlayPass::execute(RenderContext &context) {
  if (context.finalTarget == nullptr || context.overlaySpace == nullptr ||
      context.viewport == nullptr)
    return;

  context.commandList.beginRenderTarget(context.finalTarget->getHandle(),
                                        rhi::ClearDesc{});

  const float frameScale =
      static_cast<float>(context.finalTarget->getWidth()) /
      static_cast<float>(context.viewport->width);

  drawCanvasSpace(this->renderer, *context.overlaySpace, *context.finalTarget,
                  context.commandList, View2D{}, frameScale,
                  context.viewport->pixelSnap);

  context.commandList.endRenderTarget();
}

} // namespace celeste::render
