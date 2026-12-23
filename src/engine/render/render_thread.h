#pragma once

#include "engine/render/render_command.h"
#include "engine/render/render_config.h"

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

namespace celeste::window {
class Window;
}

namespace celeste::render {

class RenderThread {
private:
  window::Window *window = nullptr;
  std::string assetRoot;
  int frameBufferWidth = 0;
  int frameBufferHeight = 0;
  RenderConfig renderConfig;

  std::thread thread;

  mutable std::mutex mutex;
  std::condition_variable commandCv;
  std::condition_variable frameSlotCv;
  std::condition_variable readyCv;

  std::deque<RenderCommand> commands;
  std::size_t pendingFramePackets = 0;

  bool ready = false;
  bool failed = false;
  bool stopRequested = false;

  void loop();
  void completeFramePacket();

public:
  RenderThread() = default;
  ~RenderThread() { this->shutdown(); }

  RenderThread(const RenderThread &) = delete;
  RenderThread &operator=(const RenderThread &) = delete;

  bool start(window::Window &window, std::string assetRoot, int width,
             int height, RenderConfig renderConfig);
  void shutdown();

  void post(RenderCommand command);
  // 提交一帧，并等待该帧完成呈现后再返回。
  void submitFrameAndWait(RenderFramePacket packet);
};

} // namespace celeste::render
