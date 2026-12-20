#pragma once

#include <memory>
#include <vector>

namespace celeste::rhi {
class CommandList;
class RenderDevice;
} // namespace celeste::rhi

namespace celeste::render {

class RenderSpace;
class RenderTarget;

struct RenderViews;
struct ViewportConfig;

struct RenderContext {
  RenderSpace &space;
  const RenderViews &views;
  RenderSpace *overlaySpace = nullptr;
  RenderTarget *finalTarget = nullptr;
  const ViewportConfig *viewport = nullptr;
  rhi::CommandList &commandList;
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

protected:
  void addPass(std::unique_ptr<RenderPass> pass) {
    this->passes.push_back(std::move(pass));
  }

  void clearPasses() { this->passes.clear(); }

  void executePasses(RenderContext &context) {
    for (auto &pass : this->passes)
      pass->execute(context);
  }

public:
  virtual ~RenderPipeline() = default;

  virtual bool create(rhi::RenderDevice &device,
                      const ViewportConfig &config) = 0;

  virtual void execute(RenderContext &context) = 0;
};

} // namespace celeste::render
