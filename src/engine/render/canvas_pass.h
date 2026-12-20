#pragma once

#include "engine/render/render_pipeline.h"

namespace celeste::rhi {
class CommandList;
}

namespace celeste::render {

class Renderer2D;
class RenderSpace;
class RenderTarget;
struct View2D;

void drawCanvasSpace(Renderer2D &renderer, RenderSpace &space,
                     RenderTarget &target, rhi::CommandList &commandList,
                     const View2D &view, float renderScale, bool pixelSnap);

class Canvas2DPass : public RenderPass {
private:
  Renderer2D &renderer;
  RenderTarget &target;

public:
  Canvas2DPass(Renderer2D &renderer, RenderTarget &target)
      : renderer(renderer), target(target) {}

  void execute(RenderContext &context) override;
};

} // namespace celeste::render
