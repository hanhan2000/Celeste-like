#pragma once

#include "engine/render/render_pipeline.h"

class Renderer2D;

class Canvas2DPass : public RenderPass {
private:
  Renderer2D &renderer;

public:
  explicit Canvas2DPass(Renderer2D &renderer) : renderer(renderer) {}

  void execute(RenderContext &context) override;
};
