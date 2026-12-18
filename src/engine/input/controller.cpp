#include "controller.h"

#include "engine/window/window.h"

InputController::InputController(Window &window) : window(&window) {}

void InputController::update() {
  for (auto &[key, value] : this->mapping.getBinds()) {
    for (auto &action : value)
      action.update(this->window->isKeyPressed(key));
  }
}
