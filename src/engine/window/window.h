#pragma once

#include <GLFW/glfw3.h>

class WindowFrame {
private:
  unsigned int fbo = 0;
  unsigned int colorTexture = 0;

  int width = 0;
  int height = 0;

public:
  WindowFrame() = default;
  ~WindowFrame() { this->destroy(); }

  WindowFrame(const WindowFrame &) = delete;
  WindowFrame &operator=(const WindowFrame &) = delete;

  bool create(int width, int height);
  void destroy();

  void bind() const;
  void unbind();

  unsigned int getColorTexture() const { return this->colorTexture; }

  int getWidth() const { return this->width; }
  int getHeight() const { return this->height; }
};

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
