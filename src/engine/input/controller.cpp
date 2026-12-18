#include "controller.h"

#include "engine/service/service_host.h"
#include "engine/window/window.h"

bool InputController::initialize(ServiceHost &host) {
  this->window = host.require<Window>();
  return this->window != nullptr;
}

void InputController::update() {
  for (auto &[key, value] : this->mapping.getBinds()) {
    for (auto &action : value)
      action.update(this->window->isKeyPressed(key));
  }
}
