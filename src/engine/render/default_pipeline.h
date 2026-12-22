#pragma once

#include "engine/render/render_pipeline.h"

namespace celeste::render {

class DefaultRenderPipeline final : public RenderPipeline {
public:
  bool create(RenderPipelineInit &init) override;
  void destroy() override;

  void renderFrame(RenderPipelineContext &context) override;
};

}
