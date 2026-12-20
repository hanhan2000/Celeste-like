#pragma once

#include "engine/input/key_code.h"

#include <functional>
#include <vector>

namespace celeste::input {

enum ActionType {
  HOLD,
  PRESS,
  RELEASE,
};

class Action {
private:
  bool pressed = false;

  std::function<void()> onHold;
  std::function<void()> onPress;
  std::function<void()> onRelease;

public:
  bool isPressed() const { return this->pressed; }

  Action &set(ActionType type, std::function<void()> handle) {
    switch (type) {
    case HOLD:
      this->onHold = handle;
      return *this;

    case PRESS:
      this->onPress = handle;
      return *this;

    case RELEASE:
      this->onRelease = handle;
      return *this;
    }

    return *this;
  }

  void update(bool isDown) {
    std::vector<std::function<void()>> callbacks;
    this->update(isDown, callbacks);

    for (auto &callback : callbacks)
      callback();
  }

  void update(bool isDown, std::vector<std::function<void()>> &callbacks) {
    const bool changed = (isDown != this->pressed);
    this->pressed = isDown;

    if (changed && isDown && this->onPress) {
      callbacks.push_back(this->onPress);
      return;
    }

    if (changed && !isDown && this->onRelease) {
      callbacks.push_back(this->onRelease);
      return;
    }

    if (isDown && this->onHold) {
      callbacks.push_back(this->onHold);
      return;
    }
  }
};

} // namespace celeste::input
