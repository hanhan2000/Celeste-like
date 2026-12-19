#pragma once

#include <memory>
#include <vector>

class RenderSpace;
class RenderTarget;
struct RenderFrame;

struct RenderContext {
  RenderSpace &space;
  const RenderFrame &frame;
  RenderTarget *target3D = nullptr;
  RenderTarget *target2D = nullptr;
  RenderTarget *finalTarget = nullptr;
  int width = 0;
  int height = 0;
  float renderScale = 1.0f;
  bool pixelSnap = true;
};

class RenderPass {
public:
  virtual ~RenderPass() = default;
  virtual void execute(RenderContext &context) = 0;
};

enum class RenderPipelineType {
  Canvas2D,
  Forward3D,
};

class RenderPipeline {
private:
  std::vector<std::unique_ptr<RenderPass>> passes;

public:
  void addPass(std::unique_ptr<RenderPass> pass) {
    this->passes.push_back(std::move(pass));
  }

  void execute(RenderContext &context) {
    for (auto &pass : this->passes)
      pass->execute(context);
  }
};
