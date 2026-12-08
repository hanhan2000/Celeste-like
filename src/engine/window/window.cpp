#include "window.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <glad/gl.h>

bool WindowFrame::create(int width, int height) {
  this->destroy();

  glGenFramebuffers(1, &this->fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);

  glGenTextures(1, &this->colorTexture);
  glBindTexture(GL_TEXTURE_2D, this->colorTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, nullptr);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         this->colorTexture, 0);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::fprintf(stderr, "FBO 创建失败\n");
    this->destroy();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return false;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  this->width = width;
  this->height = height;

  return true;
}

void WindowFrame::destroy() {
  if (this->colorTexture != 0) {
    glDeleteTextures(1, &this->colorTexture);
    this->colorTexture = 0;
  }

  if (this->fbo != 0) {
    glDeleteFramebuffers(1, &this->fbo);
    this->fbo = 0;
  }

  this->width = 0;
  this->height = 0;
}

void WindowFrame::bind() const {
  glBindFramebuffer(GL_FRAMEBUFFER, this->fbo);
  glViewport(0, 0, this->width, this->height);
}

void WindowFrame::unbind() { glBindFramebuffer(GL_FRAMEBUFFER, 0); }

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
