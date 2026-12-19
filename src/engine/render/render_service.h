#pragma once

#include "engine/core/viewport.h"
#include "engine/render/renderer.h"
#include "engine/service/service.h"

#include <memory>
#include <string>

class RenderService : public Service {
private:
  Renderer renderer;

  std::unique_ptr<Viewport> viewport;

  std::string assetRoot;
  ViewportConfig viewportConfig;

public:
  RenderService(std::string assetRoot, ViewportConfig viewportConfig);
  ~RenderService() override = default;

  bool initialize(ServiceHost &host) override;
  void shutdown() override;

  void beginFrame();
  void endFrame();

  Renderer &getRenderer();
  Viewport &getViewport();
};
