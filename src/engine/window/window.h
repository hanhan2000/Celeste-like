#pragma once

#include "engine/input/key_code.h"

#include <memory>
#include <string>

class Window {
private:
  struct Impl;

  std::unique_ptr<Impl> impl;

public:
  Window();
  ~Window();

  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;

  bool createWindow(int width, int height, const std::string &title);

  bool shouldClose() const;

  void pollEvents();

  void destroy();

  void swapBuffers();

  bool isKeyPressed(KeyCode key) const;

  void getFrameBufferSize(int &width, int &height) const;
};
