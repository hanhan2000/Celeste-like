#include "window.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <glad/gl.h>

void Window::createWindow(int width, int height, const char *title) {
  this->width = width;
  this->height = height;
  this->title = title;

  if (!glfwInit()) {
    const char *desc = nullptr;
    glfwGetError(&desc);
    std::fprintf(stderr, "glfwInit 失败: %s\n", desc ? desc : "unknown");

    return;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  this->window = glfwCreateWindow(this->width, this->height, this->title,
                                  nullptr, nullptr);

  if (!this->window) {
    const char *desc = nullptr;
    glfwGetError(&desc);
    std::fprintf(stderr, "glfwCreateWindow 失败: %s\n",
                 desc ? desc : "unknown");
    glfwTerminate();
    return;
  }

  glfwMakeContextCurrent(this->window);
  glfwSwapInterval(1); // 垂直同步

  if (!gladLoadGL(glfwGetProcAddress)) {
    std::fprintf(stderr, "glad 加载失败\n");
    glfwDestroyWindow(this->window);
    glfwTerminate();
    return;
  }
}

bool Window::shouldClose() { return glfwWindowShouldClose(this->window); }

void Window::pollEvents() { glfwPollEvents(); }

void Window::destroy() {
  if (this->window != nullptr) {
    glfwDestroyWindow(this->window);
    this->window = nullptr;
  }

  glfwTerminate();
}

void Window::swapBuffers() { glfwSwapBuffers(this->window); }
