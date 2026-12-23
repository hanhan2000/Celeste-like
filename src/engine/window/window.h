#pragma once

#include "engine/input/key_code.h"
#include "engine/service/service.h"

#include <memory>
#include <string>

namespace celeste::window {

enum class GraphicsApi {
  OpenGL,
};

struct WindowDesc {
  int width = 0;
  int height = 0;
  std::string title;
  GraphicsApi graphicsApi = GraphicsApi::OpenGL;
};

class Window : public service::Service {
private:
  struct Impl;

  std::unique_ptr<Impl> impl;

  WindowDesc desc;

  bool createWindow(int width, int height, const std::string &title);
  void destroy();

public:
  explicit Window(WindowDesc desc);
  ~Window() override;

  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;

  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  bool shouldClose() const;

  void requestClose();

  void pollEvents();

  void *getNativeHandle() const;

  bool isKeyPressed(input::KeyCode key) const;

  void getFrameBufferSize(int &width, int &height) const;
};

} // namespace celeste::window
