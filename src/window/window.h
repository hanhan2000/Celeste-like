#pragma once

#include <GLFW/glfw3.h>

class Window {
private:
  int width;
  int height;
  const char *title;

  GLFWwindow *window = nullptr;

public:
  void createWindow(int width, int height, const char *title);

  bool shouldClose();

  void pollEvents();

  void destroy();

  void swapBuffers();
};
