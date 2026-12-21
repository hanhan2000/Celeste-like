#include "window.h"

#include <GLFW/glfw3.h>
#include <cstdio>
#include <iterator>
#include <utility>

namespace celeste::window {

using namespace celeste::input;
using namespace celeste::service;

namespace {

constexpr int GLFW_KEYS[] = {
    GLFW_KEY_0,
    GLFW_KEY_1,
    GLFW_KEY_2,
    GLFW_KEY_3,
    GLFW_KEY_4,
    GLFW_KEY_5,
    GLFW_KEY_6,
    GLFW_KEY_7,
    GLFW_KEY_8,
    GLFW_KEY_9,
    GLFW_KEY_A,
    GLFW_KEY_B,
    GLFW_KEY_C,
    GLFW_KEY_D,
    GLFW_KEY_E,
    GLFW_KEY_F,
    GLFW_KEY_G,
    GLFW_KEY_H,
    GLFW_KEY_I,
    GLFW_KEY_J,
    GLFW_KEY_K,
    GLFW_KEY_L,
    GLFW_KEY_M,
    GLFW_KEY_N,
    GLFW_KEY_O,
    GLFW_KEY_P,
    GLFW_KEY_Q,
    GLFW_KEY_R,
    GLFW_KEY_S,
    GLFW_KEY_T,
    GLFW_KEY_U,
    GLFW_KEY_V,
    GLFW_KEY_W,
    GLFW_KEY_X,
    GLFW_KEY_Y,
    GLFW_KEY_Z,
    GLFW_KEY_SPACE,
    GLFW_KEY_APOSTROPHE,
    GLFW_KEY_COMMA,
    GLFW_KEY_MINUS,
    GLFW_KEY_PERIOD,
    GLFW_KEY_SLASH,
    GLFW_KEY_SEMICOLON,
    GLFW_KEY_EQUAL,
    GLFW_KEY_LEFT_BRACKET,
    GLFW_KEY_BACKSLASH,
    GLFW_KEY_RIGHT_BRACKET,
    GLFW_KEY_GRAVE_ACCENT,
    GLFW_KEY_WORLD_1,
    GLFW_KEY_WORLD_2,
    GLFW_KEY_ESCAPE,
    GLFW_KEY_ENTER,
    GLFW_KEY_TAB,
    GLFW_KEY_BACKSPACE,
    GLFW_KEY_INSERT,
    GLFW_KEY_DELETE,
    GLFW_KEY_RIGHT,
    GLFW_KEY_LEFT,
    GLFW_KEY_DOWN,
    GLFW_KEY_UP,
    GLFW_KEY_PAGE_UP,
    GLFW_KEY_PAGE_DOWN,
    GLFW_KEY_HOME,
    GLFW_KEY_END,
    GLFW_KEY_CAPS_LOCK,
    GLFW_KEY_SCROLL_LOCK,
    GLFW_KEY_NUM_LOCK,
    GLFW_KEY_PRINT_SCREEN,
    GLFW_KEY_PAUSE,
    GLFW_KEY_F1,
    GLFW_KEY_F2,
    GLFW_KEY_F3,
    GLFW_KEY_F4,
    GLFW_KEY_F5,
    GLFW_KEY_F6,
    GLFW_KEY_F7,
    GLFW_KEY_F8,
    GLFW_KEY_F9,
    GLFW_KEY_F10,
    GLFW_KEY_F11,
    GLFW_KEY_F12,
    GLFW_KEY_F13,
    GLFW_KEY_F14,
    GLFW_KEY_F15,
    GLFW_KEY_F16,
    GLFW_KEY_F17,
    GLFW_KEY_F18,
    GLFW_KEY_F19,
    GLFW_KEY_F20,
    GLFW_KEY_F21,
    GLFW_KEY_F22,
    GLFW_KEY_F23,
    GLFW_KEY_F24,
    GLFW_KEY_F25,
    GLFW_KEY_KP_0,
    GLFW_KEY_KP_1,
    GLFW_KEY_KP_2,
    GLFW_KEY_KP_3,
    GLFW_KEY_KP_4,
    GLFW_KEY_KP_5,
    GLFW_KEY_KP_6,
    GLFW_KEY_KP_7,
    GLFW_KEY_KP_8,
    GLFW_KEY_KP_9,
    GLFW_KEY_KP_DECIMAL,
    GLFW_KEY_KP_DIVIDE,
    GLFW_KEY_KP_MULTIPLY,
    GLFW_KEY_KP_SUBTRACT,
    GLFW_KEY_KP_ADD,
    GLFW_KEY_KP_ENTER,
    GLFW_KEY_KP_EQUAL,
    GLFW_KEY_LEFT_SHIFT,
    GLFW_KEY_LEFT_CONTROL,
    GLFW_KEY_LEFT_ALT,
    GLFW_KEY_LEFT_SUPER,
    GLFW_KEY_RIGHT_SHIFT,
    GLFW_KEY_RIGHT_CONTROL,
    GLFW_KEY_RIGHT_ALT,
    GLFW_KEY_RIGHT_SUPER,
    GLFW_KEY_MENU,
};

static_assert(std::size(GLFW_KEYS) ==
                  static_cast<std::size_t>(KeyCode::KEY_COUNT),
              "GLFW_KEYS 必须与 KeyCode 一一对应");

int toGlfwKey(KeyCode key) {
  const int index = static_cast<int>(key);
  if (index < 0 || index >= static_cast<int>(std::size(GLFW_KEYS)))
    return GLFW_KEY_UNKNOWN;

  return GLFW_KEYS[index];
}

} // namespace

struct Window::Impl {
  GLFWwindow *handle = nullptr;

  bool glfwInitialized = false;
};

Window::Window(int width, int height, std::string title)
    : impl(std::make_unique<Impl>()), width(width), height(height),
      title(std::move(title)) {}

Window::~Window() { this->destroy(); }

bool Window::initialize(ServiceHost &) {
  return this->createWindow(this->width, this->height, this->title);
}

void Window::shutdown() { this->destroy(); }

bool Window::createWindow(int width, int height, const std::string &title) {
  if (!glfwInit()) {
    const char *desc = nullptr;
    glfwGetError(&desc);
    std::fprintf(stderr, "glfwInit 失败: %s\n", desc ? desc : "unknown");
    return false;
  }

  this->impl->glfwInitialized = true;

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  this->impl->handle =
      glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);

  if (!this->impl->handle) {
    const char *desc = nullptr;
    glfwGetError(&desc);
    std::fprintf(stderr, "glfwCreateWindow 失败: %s\n",
                 desc ? desc : "unknown");
    this->destroy();
    return false;
  }

  glfwMakeContextCurrent(this->impl->handle);

  return true;
}

bool Window::shouldClose() const {
  if (this->impl->handle == nullptr)
    return true;

  return glfwWindowShouldClose(this->impl->handle) != 0;
}

void Window::requestClose() {
  if (this->impl->handle == nullptr)
    return;

  glfwSetWindowShouldClose(this->impl->handle, GLFW_TRUE);
}

void Window::pollEvents() { glfwPollEvents(); }

void Window::destroy() {
  if (this->impl->handle != nullptr) {
    glfwDestroyWindow(this->impl->handle);
    this->impl->handle = nullptr;
  }

  if (this->impl->glfwInitialized) {
    glfwTerminate();
    this->impl->glfwInitialized = false;
  }
}

void *Window::getNativeHandle() const { return this->impl->handle; }

bool Window::makeContextCurrent() {
  if (this->impl->handle == nullptr)
    return false;

  glfwMakeContextCurrent(this->impl->handle);
  return true;
}

void Window::releaseContext() {
  glfwMakeContextCurrent(nullptr);
}

bool Window::isKeyPressed(KeyCode key) const {
  if (this->impl->handle == nullptr)
    return false;

  const int glfwKey = toGlfwKey(key);
  if (glfwKey == GLFW_KEY_UNKNOWN)
    return false;

  return glfwGetKey(this->impl->handle, glfwKey) == GLFW_PRESS;
}

void Window::getFrameBufferSize(int &width, int &height) const {
  if (this->impl->handle == nullptr) {
    width = 0;
    height = 0;
    return;
  }

  glfwGetFramebufferSize(this->impl->handle, &width, &height);
}

} // namespace celeste::window
