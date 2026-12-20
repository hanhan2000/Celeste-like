#pragma once

#include "engine/render/render_pipeline.h"

namespace celeste::render {

class Renderer2D;

class OverlayPass : public RenderPass {
private:
  Renderer2D &renderer;

public:
  explicit OverlayPass(Renderer2D &renderer) : renderer(renderer) {}

  void execute(RenderContext &context) override;
};

} // namespace celeste::render
