#pragma once

#include <GLFW/glfw3.h>

class Window {
private:
  int width;
  int height;
  const char *title;

  GLFWwindow *window = nullptr;

public:
  Window() = default;
  ~Window() { this->destroy(); }

  void createWindow(int width, int height, const char *title);

  GLFWwindow *getHandle() { return this->window; }

  void getFrameBufferSize(int &width, int &height) {
    glfwGetFramebufferSize(this->window, &width, &height);
  }

  bool shouldClose();

  void pollEvents();

  void destroy();

  void swapBuffers();
};
