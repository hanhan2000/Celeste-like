#include "window.h"

#include <GLFW/glfw3.h>

#include <cstdio>

void Window::createWindow(int width, int height, const char *title) {
  if (!glfwInit()) {
    const char *desc = nullptr;
    glfwGetError(&desc);
    std::fprintf(stderr, "glfwInit 失败: %s\n", desc ? desc : "unknown");

    return;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window = glfwCreateWindow(width, height, title, nullptr, nullptr);

  if (!window) {
    const char *desc = nullptr;
    glfwGetError(&desc);
    std::fprintf(stderr, "glfwCreateWindow 失败: %s\n",
                 desc ? desc : "unknown");
    glfwTerminate();
    return;
  }

  glfwMakeContextCurrent(window);
  glfwSwapInterval(1); // 垂直同步

  while (!glfwWindowShouldClose(window)) {
    glfwPollEvents();

    glViewport(0, 0, width, height);
    glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
      glfwSetWindowShouldClose(window, GLFW_TRUE);

    glfwSwapBuffers(window);
  }

  glfwDestroyWindow(window);
  glfwTerminate();
}

void Window::run() {}
