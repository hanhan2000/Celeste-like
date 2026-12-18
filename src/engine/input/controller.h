#pragma once

#include "engine/input/mapping.h"
#include "engine/service/service.h"

class Window;

class InputController : public Service {
private:
  Window *window = nullptr;

  InputMapping mapping;

public:
  InputController() = default;
  ~InputController() override = default;

  InputController(const InputController &) = delete;
  InputController &operator=(const InputController &) = delete;

  bool initialize(ServiceHost &host) override;

  InputMapping &getMapping() { return this->mapping; }

  void update();
};
