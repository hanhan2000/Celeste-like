#include "engine/input/mapping.h"

#include <GLFW/glfw3.h>

class InputController {
private:
  GLFWwindow *device;

  InputMapping *mapping;

public:
  InputController() = default;
  ~InputController() { delete this->mapping; }

  InputController(GLFWwindow *device, InputMapping *mapping)
      : device(device), mapping(mapping) {}

  InputController(const InputController &) = delete;
  InputController &operator=(const InputController &) = delete;

  InputMapping *getMapping() { return this->mapping; }

  void update();
};
