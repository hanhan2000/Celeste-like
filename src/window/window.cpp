#define GLFW_INCLUDE_NONE
#include <glad/gl.h>

#include "window.h"

#include "../gfx/shader.h"

#include <GLFW/glfw3.h>

#include <cstdio>
#include <string>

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

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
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

  // if (!gladLoadGL(glfwGetProcAddress)) {
  //   std::fprintf(stderr, "glad 加载失败\n");
  //   glfwDestroyWindow(this->window);
  //   glfwTerminate();
  //   return;
  // }
  //
  // const std::string assetDir = CELESTE_ASSET_DIR;
  // Shader shader;
  // if (!shader.load(assetDir + "/shaders/triangle.vert",
  //                  assetDir + "/shaders/triangle.frag")) {
  //   std::fprintf(stderr, "shader 加载失败\n");
  //   glfwDestroyWindow(this->window);
  //   glfwTerminate();
  //   return;
  // }

  // const float vertices[] = {
  //     -0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.5f, 0.0f,
  // };
  //
  // GLuint vao = 0;
  // glGenVertexArrays(1, &vao);
  // glBindVertexArray(vao);
  //
  // GLuint vbo = 0;
  // glGenBuffers(1, &vbo);
  // glBindBuffer(GL_ARRAY_BUFFER, vbo);
  // glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
  //
  // glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float),
  //                       (const void *)0);
  // glEnableVertexAttribArray(0);

  // while (!glfwWindowShouldClose(this->window)) {
  //   this->pollEvents();
  //
  //   glViewport(0, 0, width, height);
  //   glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
  //   glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  //
  //   shader.use();
  //   glBindVertexArray(vao);
  //   glDrawArrays(GL_TRIANGLES, 0, 3);
  //
  //   if (glfwGetKey(this->window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
  //     glfwSetWindowShouldClose(this->window, GLFW_TRUE);
  //
  //   glfwSwapBuffers(this->window);
  // }

  // glDeleteVertexArrays(1, &vao);
  // glDeleteBuffers(1, &vbo);
  // glfwDestroyWindow(this->window);
  // glfwTerminate();
}

bool Window::shouldClose() { return glfwWindowShouldClose(this->window); }

void Window::pollEvents() { glfwPollEvents(); }

void Window::destroy() {
  glfwDestroyWindow(this->window);
  glfwTerminate();
}

void Window::swapBuffers() { glfwSwapBuffers(this->window); }
