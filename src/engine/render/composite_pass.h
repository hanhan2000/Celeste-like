#pragma once

#include "engine/render/render_pipeline.h"
#include "engine/render/shader.h"

#include <string>

class CompositePass : public RenderPass {
private:
  Shader shader;
  unsigned int vao = 0;
  unsigned int vbo = 0;

public:
  CompositePass() = default;
  ~CompositePass() override;

  CompositePass(const CompositePass &) = delete;
  CompositePass &operator=(const CompositePass &) = delete;

  bool create(const std::string &assetRoot);
  void destroy();

  void execute(RenderContext &context) override;
};
