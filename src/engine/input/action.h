#pragma once

#include "engine/input/key_code.h"

#include <functional>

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
    const bool changed = (isDown != this->pressed);
    this->pressed = isDown;

    if (changed && isDown && this->onPress) {
      this->onPress();
      return;
    }

    if (changed && !isDown && this->onRelease) {
      this->onRelease();
      return;
    }

    if (isDown && this->onHold) {
      this->onHold();
      return;
    }
  }
};
