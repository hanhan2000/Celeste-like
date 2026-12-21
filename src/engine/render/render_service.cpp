#include "engine/render/render_service.h"

#include "engine/render/canvas_pipeline.h"
#include "engine/render/forward_pipeline.h"
#include "engine/render/render_pipeline.h"
#include "engine/render/render_space.h"
#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "engine/service/service_host.h"
#include "engine/window/window.h"

#include <utility>

namespace celeste::render {

using namespace celeste::service;
using namespace celeste::window;

RenderService::RenderService(std::string assetRoot)
    : viewport(std::make_unique<SimpleTargetViewport>()),
      assetRoot(std::move(assetRoot)) {}

RenderService::~RenderService() = default;

bool RenderService::initialize(ServiceHost &host) {
  Window *window = host.require<Window>();
  if (window == nullptr)
    return false;

  this->window = window;

  this->device = rhi::createRenderDevice(rhi::Backend::OpenGL, true);
  if (!this->device) {
    this->shutdown();
    return false;
  }

  rhi::SwapChainDesc swapChainDesc;
  swapChainDesc.nativeWindow = window->getNativeHandle();
  this->swapChain = this->device->createSwapChain(swapChainDesc);
  if (!this->swapChain) {
    this->shutdown();
    return false;
  }

  this->commandList = this->device->createCommandList();
  if (!this->commandList) {
    this->shutdown();
    return false;
  }

  if (!this->renderer2D.create(*this->device,
                               this->assetRoot + "/shaders/component.vert",
                               this->assetRoot + "/shaders/component.frag")) {
    this->shutdown();
    return false;
  }

  if (!this->renderer3D.create(*this->device, this->assetRoot)) {
    this->shutdown();
    return false;
  }

  return true;
}

void RenderService::shutdown() {
  this->activePipeline.reset();
  this->viewport.reset();
  this->renderer3D.destroy();
  this->renderer2D.destroy();
  this->recording = false;
  this->commandList.reset();
  if (this->device != nullptr && this->swapChain)
    this->device->destroySwapChain(this->swapChain);
  this->swapChain = {};
  this->device.reset();
  this->window = nullptr;
}

std::unique_ptr<RenderPipeline>
RenderService::createPipeline(const RenderPresentation &presentation) {
  if (presentation.pipeline == RenderPipelineType::Canvas2D)
    return std::make_unique<Canvas2DPipeline>(this->renderer2D,
                                              this->assetRoot);

  return std::make_unique<ForwardPipeline>(this->renderer2D, this->renderer3D,
                                           this->assetRoot,
                                           presentation.postProcess);
}

bool RenderService::setPresentation(const RenderPresentation &presentation) {
  if (this->window == nullptr || this->device == nullptr ||
      this->viewport == nullptr)
    return false;

  if (!this->viewport->init(*this->device, presentation.viewport))
    return false;

  this->activePipeline = this->createPipeline(presentation);
  if (this->activePipeline == nullptr)
    return false;

  if (!this->activePipeline->create(*this->device, presentation.viewport)) {
    this->activePipeline.reset();
    return false;
  }

  return true;
}

void RenderService::render(RenderSpace &space, const RenderViews &views,
                           RenderSpace *overlaySpace) {
  if (this->viewport == nullptr || this->activePipeline == nullptr ||
      this->device == nullptr || this->commandList == nullptr)
    return;

  RenderTarget *finalTarget = this->viewport->getTarget();
  if (finalTarget == nullptr)
    return;

  this->device->beginFrame(this->swapChain);
  this->commandList->begin();
  this->recording = true;

  RenderContext context{space,
                        views,
                        overlaySpace,
                        finalTarget,
                        &this->viewport->getConfig(),
                        *this->commandList};
  this->activePipeline->execute(context);
}

void RenderService::endFrame() {
  if (this->device == nullptr || !this->swapChain)
    return;

  if (!this->recording || this->commandList == nullptr ||
      this->viewport == nullptr || this->viewport->getTarget() == nullptr) {
    this->device->beginFrame(this->swapChain);
    this->device->present(this->swapChain);
    return;
  }

  RenderTarget *finalTarget = this->viewport->getTarget();
  const rhi::RenderTargetHandle swapTarget =
      this->device->getSwapChainRenderTarget(this->swapChain);
  const int frameBufferWidth = this->device->getRenderTargetWidth(swapTarget);
  const int frameBufferHeight = this->device->getRenderTargetHeight(swapTarget);

  rhi::ClearDesc clear;
  clear.color = true;
  clear.r = 0.08f;
  clear.g = 0.09f;
  clear.b = 0.12f;
  clear.a = 1.0f;
  this->commandList->beginRenderTarget(swapTarget, clear);

  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
  this->viewport->getScreenRect(frameBufferWidth, frameBufferHeight, x, y,
                                width, height);

  this->renderer2D.begin(*this->commandList, frameBufferWidth,
                         frameBufferHeight);
  this->renderer2D.drawFrame(*finalTarget, x, y, width, height);
  this->renderer2D.flush();

  this->commandList->endRenderTarget();
  this->commandList->end();
  this->device->submit(*this->commandList);
  this->device->present(this->swapChain);
  this->recording = false;
}

rhi::RenderDevice &RenderService::getDevice() { return *this->device; }

} // namespace celeste::render
