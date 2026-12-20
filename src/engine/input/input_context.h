#pragma once

#include "engine/input/mapping.h"

namespace celeste::input {

class InputContext {
private:
  InputMapping mapping;

public:
  InputContext() = default;
  ~InputContext() = default;

  InputContext(const InputContext &) = delete;
  InputContext &operator=(const InputContext &) = delete;

  InputMapping &getMapping() { return this->mapping; }

  void releaseAll() { this->mapping.releaseAll(); }
};

} // namespace celeste::input
