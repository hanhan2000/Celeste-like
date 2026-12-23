#include "engine/render/render_core.h"

#include "engine/rhi/command_list.h"
#include "engine/rhi/device.h"
#include "engine/window/window.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace celeste::render {

bool RenderCore::initialize(window::Window &window,
                            const RenderConfig &renderConfig,
                            const std::string &assetRoot, int width,
                            int height) {
  rhi::DeviceDesc deviceDesc;
  deviceDesc.backend = renderConfig.backend;
  deviceDesc.nativeWindow = window.getNativeHandle();
  this->device = rhi::createRenderDevice(deviceDesc).release();
  if (this->device == nullptr) {
    std::fprintf(stderr, "RenderCore: 渲染设备创建失败\n");
    this->shutdown();
    return false;
  }

  this->swapChainWidth = static_cast<std::uint32_t>(std::max(width, 1));
  this->swapChainHeight = static_cast<std::uint32_t>(std::max(height, 1));

  rhi::SwapChainDesc swapChainDesc;
  swapChainDesc.nativeWindow = window.getNativeHandle();
  swapChainDesc.width = this->swapChainWidth;
  swapChainDesc.height = this->swapChainHeight;
  swapChainDesc.vsync = renderConfig.vsync;
  this->swapChain = this->device->createSwapChain(swapChainDesc);
  if (!this->swapChain) {
    std::fprintf(stderr, "RenderCore: swapchain 创建失败\n");
    this->shutdown();
    return false;
  }

  for (FrameSlot &slot : this->frameSlots) {
    slot.commandList = this->device->createCommandList();
    slot.fence = this->device->createFence();
    if (slot.commandList == nullptr || !slot.fence) {
      std::fprintf(stderr, "RenderCore: 帧槽资源创建失败\n");
      this->shutdown();
      return false;
    }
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
  this->frameRenderer.destroy();
  this->resources.shutdown();
  this->targetPool.shutdown();

  for (FrameSlot &slot : this->frameSlots) {
    slot.commandList.reset();
    if (this->device != nullptr && slot.fence)
      this->device->destroyFence(slot.fence);
    slot.fence = {};
  }

  if (this->device != nullptr && this->swapChain)
    this->device->destroySwapChain(this->swapChain);
  this->swapChain = {};

  delete this->device;
  this->device = nullptr;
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

  const InFlightFrame frame = this->inFlight.front();
  this->device->waitFence(this->frameSlots[frame.slot].fence, UINT64_MAX);
  this->inFlight.pop_front();
  this->retireFrame(frame.serial);
}

void RenderCore::retireCompletedFrames(bool waitAll) {
  while (!this->inFlight.empty()) {
    const InFlightFrame &frame = this->inFlight.front();
    const rhi::FenceHandle fence = this->frameSlots[frame.slot].fence;
    if (!this->device->isFenceSignaled(fence)) {
      if (!waitAll)
        break;
      this->device->waitFence(fence, UINT64_MAX);
    }

    const InFlightFrame completed = this->inFlight.front();
    this->inFlight.pop_front();
    this->retireFrame(completed.serial);
  }
}

void RenderCore::waitIdle() {
  if (this->device == nullptr)
    return;

  this->retireCompletedFrames(true);
  this->device->waitIdle();
  this->runDeferredDeletes(this->lastSubmittedSerial);
}

void RenderCore::renderFrame(RenderFramePacket packet) {
  if (this->device == nullptr || !this->swapChain)
    return;

  this->retireCompletedFrames(false);
  while (this->inFlight.size() >= MAX_FRAMES_IN_FLIGHT)
    this->waitOldestFrame();

  std::uint32_t imageIndex = 0;
  const rhi::FrameResult acquired =
      this->device->acquireNextImage(this->swapChain, imageIndex);
  if (acquired == rhi::FrameResult::OutOfDate) {
    this->resizeSwapChain(static_cast<int>(this->swapChainWidth),
                          static_cast<int>(this->swapChainHeight));
    return;
  }
  if (acquired != rhi::FrameResult::Success &&
      acquired != rhi::FrameResult::Suboptimal)
    return;

  const std::uint64_t serial = this->nextFrameSerial++;
  const std::uint32_t slotIndex = static_cast<std::uint32_t>(
      (serial - 1) % MAX_FRAMES_IN_FLIGHT);
  FrameSlot &slot = this->frameSlots[slotIndex];

  if (!this->device->resetFence(slot.fence))
    return;

  const rhi::RenderTargetHandle outputHandle =
      this->device->getSwapChainRenderTarget(this->swapChain, imageIndex);
  const RenderTargetRef output =
      getRenderTargetRef(*this->device, outputHandle);

  slot.commandList->begin();
  if (output.handle) {
    this->frameRenderer.renderFrame(packet, *slot.commandList, output,
                                    this->resources, this->targetPool, serial,
                                    slotIndex);
    if (output.colorTexture) {
      slot.commandList->transitionTexture(
          output.colorTexture, rhi::ResourceState::RenderTarget,
          rhi::ResourceState::Present);
    }
  }
  slot.commandList->end();

  rhi::CommandList *commandLists[] = {slot.commandList.get()};
  const rhi::FrameResult submitted =
      this->device->submit(rhi::SubmitInfo{
          .commandLists = commandLists,
          .fence = slot.fence,
          .presentSwapChain = this->swapChain,
      });
  if (submitted != rhi::FrameResult::Success) {
    std::fprintf(stderr, "RenderCore: 帧提交失败\n");
    return;
  }

  this->lastSubmittedSerial = serial;
  this->inFlight.push_back(InFlightFrame{serial, slotIndex});
}

void RenderCore::resizeSwapChain(int width, int height) {
  if (this->device == nullptr || !this->swapChain)
    return;

  this->swapChainWidth = static_cast<std::uint32_t>(std::max(width, 1));
  this->swapChainHeight = static_cast<std::uint32_t>(std::max(height, 1));
  this->waitIdle();
  this->device->resizeSwapChain(this->swapChain, this->swapChainWidth,
                                this->swapChainHeight);
}

} // namespace celeste::render
