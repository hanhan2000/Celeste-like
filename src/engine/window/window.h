#pragma once

#include "engine/input/key_code.h"
#include "engine/service/service.h"

#include <memory>
#include <string>

namespace celeste::window {

class Window : public service::Service {
private:
  struct Impl;

  std::unique_ptr<Impl> impl;

  int width = 0;
  int height = 0;
  std::string title;

  bool createWindow(int width, int height, const std::string &title);
  void destroy();

public:
  Window(int width, int height, std::string title);
  ~Window() override;

  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;

  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  bool shouldClose() const;

  void requestClose();

  void pollEvents();

  void *getNativeHandle() const;

  bool makeContextCurrent();

  void releaseContext();

  bool isKeyPressed(input::KeyCode key) const;

  void getFrameBufferSize(int &width, int &height) const;
};

} // namespace celeste::window
