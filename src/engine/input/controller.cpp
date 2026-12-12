#include "controller.h"

#include <GLFW/glfw3.h>

void InputController::update() {
  for (auto &[key, value] : this->mapping->getBinds()) {
    for (auto &action : value) {
      action.update(glfwGetKey(this->device, key) == GLFW_PRESS);
    }
  }
}
