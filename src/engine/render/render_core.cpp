#include "engine/render/render_core.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "engine/window/window.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace celeste::render {

bool RenderCore::initialize(window::Window &window, const std::string &assetRoot,
                            int width, int height) {
  this->window = &window;
  if (!window.makeContextCurrent()) {
    std::fprintf(stderr, "RenderCore: 无法在渲染线程绑定 GL context\n");
    return false;
  }

  this->device = rhi::createRenderDevice(rhi::Backend::OpenGL, true).release();
  if (this->device == nullptr) {
    std::fprintf(stderr, "RenderCore: 渲染设备创建失败\n");
    this->shutdown();
    return false;
  }

  rhi::SwapChainDesc swapChainDesc;
  swapChainDesc.nativeWindow = window.getNativeHandle();
  swapChainDesc.width = width;
  swapChainDesc.height = height;
  this->swapChain = this->device->createSwapChain(swapChainDesc);
  if (!this->swapChain) {
    std::fprintf(stderr, "RenderCore: swapchain 创建失败\n");
    this->shutdown();
    return false;
  }

  this->commandList = this->device->createCommandList();
  if (this->commandList == nullptr) {
    std::fprintf(stderr, "RenderCore: command list 创建失败\n");
    this->shutdown();
    return false;
  }

  this->resources.initialize(*this->device);
  this->targetPool.initialize(*this->device);

  if (!this->frameRenderer.create(*this->device, assetRoot)) {
    std::fprintf(stderr, "RenderCore: frame renderer 创建失败\n");
    this->shutdown();
    return false;
  }

  return true;
}

void RenderCore::destroyDeviceResources() {
  this->resources.shutdown();
  this->frameRenderer.destroy();
  this->targetPool.shutdown();
  this->commandList.reset();

  if (this->device != nullptr && this->swapChain)
    this->device->destroySwapChain(this->swapChain);
  this->swapChain = {};

  delete this->device;
  this->device = nullptr;
  this->window = nullptr;
}

void RenderCore::shutdown() {
  if (this->device != nullptr)
    this->waitIdle();

  for (DeferredDelete &entry : this->deferredDeletes)
    entry.execute(*this);
  this->deferredDeletes.clear();
  this->inFlight.clear();

  this->destroyDeviceResources();
}

void RenderCore::runDeferredDeletes(std::uint64_t completedSerial) {
  std::vector<DeferredDelete> remaining;
  remaining.reserve(this->deferredDeletes.size());
  for (DeferredDelete &entry : this->deferredDeletes) {
    if (entry.retireAfterSerial <= completedSerial)
      entry.execute(*this);
    else
      remaining.push_back(std::move(entry));
  }
  this->deferredDeletes = std::move(remaining);
}

void RenderCore::deferDelete(std::function<void(RenderCore &)> execute) {
  if (this->inFlight.empty()) {
    execute(*this);
    return;
  }

  this->deferredDeletes.push_back(DeferredDelete{
      .retireAfterSerial = this->lastSubmittedSerial,
      .execute = std::move(execute),
  });
}

void RenderCore::applyResourceCommand(RenderCommand &command) {
  if (auto *create = std::get_if<CreateTextureCommand>(&command)) {
    this->resources.createTexture(create->id, create->upload, create->sampler);
    return;
  }
  if (auto *update = std::get_if<UpdateTextureSamplerCommand>(&command)) {
    this->resources.updateTextureSampler(update->id, update->sampler);
    return;
  }
  if (auto *destroy = std::get_if<DestroyTextureCommand>(&command)) {
    const TextureResourceId id = destroy->id;
    this->deferDelete(
        [id](RenderCore &core) { core.resources.destroyTexture(id); });
    return;
  }
  if (auto *create = std::get_if<CreateMeshCommand>(&command)) {
    this->resources.createMesh(create->id, create->data);
    return;
  }
  if (auto *destroy = std::get_if<DestroyMeshCommand>(&command)) {
    const MeshResourceId id = destroy->id;
    this->deferDelete(
        [id](RenderCore &core) { core.resources.destroyMesh(id); });
    return;
  }
  if (auto *create = std::get_if<CreateMaterialCommand>(&command)) {
    this->resources.createMaterial(create->id, create->desc);
    return;
  }
  if (auto *destroy = std::get_if<DestroyMaterialCommand>(&command)) {
    const MaterialResourceId id = destroy->id;
    this->deferDelete(
        [id](RenderCore &core) { core.resources.destroyMaterial(id); });
    return;
  }
  if (auto *registration =
          std::get_if<RegisterViewRendererCommand>(&command)) {
    this->frameRenderer.registerViewRenderer(
        registration->id, registration->name,
        std::move(registration->factory));
    return;
  }
  if (auto *registration =
          std::get_if<RegisterRenderPipelineCommand>(&command)) {
    this->frameRenderer.registerRenderPipeline(
        registration->id, registration->name,
        std::move(registration->factory));
    return;
  }
  if (auto *set = std::get_if<SetRenderPipelineCommand>(&command)) {
    this->frameRenderer.setRenderPipeline(set->pipeline);
    return;
  }
}

void RenderCore::retireFrame(std::uint64_t serial) {
  this->targetPool.retireFrame(serial);
  this->runDeferredDeletes(serial);
}

void RenderCore::waitOldestFrame() {
  if (this->inFlight.empty())
    return;

  InFlightFrame frame = this->inFlight.front();
  this->device->waitFence(frame.fence, UINT64_MAX);
  this->device->destroyFence(frame.fence);
  this->inFlight.pop_front();
  this->retireFrame(frame.serial);
}

void RenderCore::retireCompletedFrames(bool waitAll) {
  while (!this->inFlight.empty()) {
    const InFlightFrame &frame = this->inFlight.front();
    if (!this->device->isFenceSignaled(frame.fence)) {
      if (!waitAll)
        break;
      this->device->waitFence(frame.fence, UINT64_MAX);
    }

    const InFlightFrame completed = this->inFlight.front();
    this->inFlight.pop_front();
    this->device->destroyFence(completed.fence);
    this->retireFrame(completed.serial);
  }
}

void RenderCore::waitIdle() {
  if (this->device == nullptr)
    return;

  this->retireCompletedFrames(true);
  this->runDeferredDeletes(this->lastSubmittedSerial);
}

void RenderCore::renderFrame(RenderFramePacket packet) {
  if (this->device == nullptr || this->commandList == nullptr ||
      !this->swapChain)
    return;

  this->retireCompletedFrames(false);
  while (this->inFlight.size() >= MAX_FRAMES_IN_FLIGHT)
    this->waitOldestFrame();

  if (!this->device->beginFrame(this->swapChain))
    return;

  const std::uint64_t serial = this->nextFrameSerial++;
  const std::uint32_t frameSlot = static_cast<std::uint32_t>(
      (serial - 1) % MAX_FRAMES_IN_FLIGHT);

  const rhi::RenderTargetHandle outputHandle =
      this->device->getSwapChainRenderTarget(this->swapChain);
  const RenderTargetRef output =
      getRenderTargetRef(*this->device, outputHandle);
  if (!output.handle) {
    this->device->present(this->swapChain);
    return;
  }

  this->commandList->begin();
  this->frameRenderer.renderFrame(packet, *this->commandList, output,
                                  this->resources, this->targetPool, serial,
                                  frameSlot);
  this->commandList->end();

  const rhi::FenceHandle fence = this->device->createFence();
  this->device->submit(*this->commandList, fence);
  this->device->present(this->swapChain);

  this->lastSubmittedSerial = serial;
  this->inFlight.push_back(InFlightFrame{fence, serial});
}

void RenderCore::resizeSwapChain(int width, int height) {
  if (this->device != nullptr)
    this->device->resizeSwapChain(this->swapChain, width, height);
}

} // namespace celeste::render
