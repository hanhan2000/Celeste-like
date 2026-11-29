#include <GLFW/glfw3.h>

#include <cstdio>

class Window {
private:
  int width;
  int height;
  const char *title;

  GLFWwindow *window = nullptr;

public:
  void createWindow(int width, int height, const char *title);
};
