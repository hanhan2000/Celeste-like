#include "engine/render/render_service.h"

#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <utility>

RenderService::RenderService(std::string assetRoot,
                             ViewportConfig viewportConfig)
    : viewport(std::make_unique<SimpleTargetViewport>()),
      assetRoot(std::move(assetRoot)), viewportConfig(viewportConfig) {}

bool RenderService::initialize(ServiceHost &host) {
  Window *window = host.require<Window>();
  if (window == nullptr)
    return false;

  if (!this->renderer.create(this->assetRoot + "/shaders/component.vert",
                             this->assetRoot + "/shaders/component.frag"))
    return false;

  if (!this->viewport->init(this->viewportConfig, *window, this->renderer)) {
    this->renderer.destroy();
    return false;
  }

  return true;
}

void RenderService::shutdown() {
  this->viewport.reset();
  this->renderer.destroy();
}

void RenderService::beginFrame() { this->viewport->bind(); }

void RenderService::endFrame() {
  this->renderer.flush();
  this->viewport->unbind();
}

Renderer &RenderService::getRenderer() { return this->renderer; }

Viewport &RenderService::getViewport() { return *this->viewport; }
