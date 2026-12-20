#pragma once

#include "engine/render/render_pipeline.h"

namespace celeste::render {

class Renderer3D;
class RenderTarget;

class Forward3DPass : public RenderPass {
private:
  Renderer3D &renderer;
  RenderTarget &target;

public:
  Forward3DPass(Renderer3D &renderer, RenderTarget &target)
      : renderer(renderer), target(target) {}

  void execute(RenderContext &context) override;
};

} // namespace celeste::render
