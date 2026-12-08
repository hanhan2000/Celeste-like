#include "controller.h"

#include <GLFW/glfw3.h>

void InputController::update() {
  for (auto &[key, value] : this->mapping->getBinds()) {

    for (auto &action : value) {
      action.setPressed(glfwGetKey(this->device, key));

      if (action.isPressed())
        action.run();
    }
  }
}
