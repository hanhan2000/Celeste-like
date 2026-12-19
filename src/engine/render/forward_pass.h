#pragma once

#include "engine/render/render_pipeline.h"

class Renderer3D;

class Forward3DPass : public RenderPass {
private:
  Renderer3D &renderer;

public:
  explicit Forward3DPass(Renderer3D &renderer) : renderer(renderer) {}

  void execute(RenderContext &context) override;
};
