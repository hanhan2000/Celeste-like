#pragma once

#include "engine/input/mapping.h"

class Window;

class InputController {
private:
  Window *window = nullptr;

  InputMapping mapping;

public:
  explicit InputController(Window &window);
  ~InputController() = default;

  InputController(const InputController &) = delete;
  InputController &operator=(const InputController &) = delete;

  InputMapping &getMapping() { return this->mapping; }

  void update();
};
