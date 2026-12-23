#include "engine/render/render_thread.h"

#include "engine/render/render_core.h"
#include "engine/render/render_constants.h"
#include "engine/window/window.h"

#include <utility>

namespace celeste::render {

bool RenderThread::start(window::Window &window, std::string assetRoot,
                         int width, int height, RenderConfig renderConfig) {
  this->window = &window;
  this->assetRoot = std::move(assetRoot);
  this->frameBufferWidth = width;
  this->frameBufferHeight = height;
  this->renderConfig = renderConfig;

  this->thread = std::thread([this] { this->loop(); });

  std::unique_lock lock(this->mutex);
  this->readyCv.wait(lock, [this] { return this->ready; });
  const bool ok = !this->failed;
  lock.unlock();

  if (!ok && this->thread.joinable())
    this->thread.join();
  return ok;
}

void RenderThread::loop() {
  RenderCore core;
  const bool ok = core.initialize(*this->window, this->renderConfig,
                                  this->assetRoot,
                                  this->frameBufferWidth,
                                  this->frameBufferHeight);
  {
    std::lock_guard lock(this->mutex);
    this->failed = !ok;
    this->ready = true;
  }
  this->readyCv.notify_all();

  if (!ok) {
    return;
  }

  while (true) {
    RenderCommand command;
    {
      std::unique_lock lock(this->mutex);
      this->commandCv.wait(lock, [this] {
        return !this->commands.empty() || this->stopRequested;
      });

      if (this->commands.empty() && this->stopRequested)
        break;

      command = std::move(this->commands.front());
      this->commands.pop_front();
    }

    if (auto *frame = std::get_if<RenderFrameCommand>(&command)) {
      core.renderFrame(std::move(frame->packet));
      this->completeFramePacket();
    } else if (auto *resize =
                   std::get_if<ResizeSwapChainCommand>(&command)) {
      core.resizeSwapChain(resize->width, resize->height);
    } else {
      core.applyResourceCommand(command);
    }
  }

  core.waitIdle();
  core.shutdown();
}

void RenderThread::shutdown() {
  {
    std::lock_guard lock(this->mutex);
    this->stopRequested = true;
  }
  this->commandCv.notify_all();
  this->frameSlotCv.notify_all();

  if (this->thread.joinable())
    this->thread.join();
}

void RenderThread::post(RenderCommand command) {
  {
    std::lock_guard lock(this->mutex);
    if (this->stopRequested)
      return;
    this->commands.push_back(std::move(command));
  }
  this->commandCv.notify_one();
}

void RenderThread::submitFrameAndWait(RenderFramePacket packet) {
  std::unique_lock lock(this->mutex);
  this->frameSlotCv.wait(lock, [this] {
    return this->pendingFramePackets < MAX_PENDING_FRAME_PACKETS ||
           this->stopRequested;
  });
  if (this->stopRequested)
    return;

  this->commands.push_back(
      RenderCommand{RenderFrameCommand{std::move(packet)}});
  ++this->pendingFramePackets;
  lock.unlock();
  this->commandCv.notify_one();

  lock.lock();
  this->frameSlotCv.wait(lock, [this] {
    return this->pendingFramePackets == 0 || this->stopRequested;
  });
}

void RenderThread::completeFramePacket() {
  {
    std::lock_guard lock(this->mutex);
    if (this->pendingFramePackets > 0)
      --this->pendingFramePackets;
  }
  this->frameSlotCv.notify_all();
}

} // namespace celeste::render
