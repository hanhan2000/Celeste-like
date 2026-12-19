#pragma once

#include "engine/core/viewport.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/render_target.h"
#include "engine/render/renderer2d.h"
#include "engine/render/renderer3d.h"
#include "engine/service/service.h"

#include <memory>
#include <string>

class RenderSpace;
struct RenderFrame;

class RenderService : public Service {
private:
  Renderer2D renderer2D;
  Renderer3D renderer3D;

  RenderTarget target3D;
  RenderTarget target2D;

  std::unique_ptr<Viewport> viewport;

  std::unique_ptr<RenderPipeline> pipeline2D;
  std::unique_ptr<RenderPipeline> pipelineForward;
  RenderPipeline *activePipeline = nullptr;

  std::string assetRoot;
  Window *window = nullptr;

public:
  explicit RenderService(std::string assetRoot);
  ~RenderService() override = default;

  bool initialize(ServiceHost &host) override;
  void shutdown() override;

  bool setViewportConfig(const ViewportConfig &config);
  void setPipeline(RenderPipelineType type);

  void beginFrame();
  void render(RenderSpace &space, const RenderFrame &frame);
  void endFrame(float sceneFadeAlpha = 0.0f);
};
