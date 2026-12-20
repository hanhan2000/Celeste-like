#pragma once

#include "engine/core/easing.h"

#include <algorithm>

namespace celeste::core {

template <typename T>
class Tween {
private:
  enum class State {
    Idle,
    Running,
    Finished,
    Stopped,
  };

  T from{};
  T to{};

  float elapsed = 0.0f;
  float duration = 0.0f;

  Easing::Function easing = Easing::linear;
  State state = State::Idle;

  static T interpolate(const T &from, const T &to, float progress) {
    return from + (to - from) * progress;
  }

public:
  void start(const T &from, const T &to, float duration,
             Easing::Function easing = Easing::linear) {
    this->from = from;
    this->to = to;
    this->elapsed = 0.0f;
    this->duration = std::max(duration, 0.0f);
    this->easing = easing == nullptr ? Easing::linear : easing;
    this->state =
        this->duration > 0.0f ? State::Running : State::Finished;
  }

  void stop() {
    if (this->state == State::Running)
      this->state = State::Stopped;
  }

  void update(float dt) {
    if (this->state != State::Running)
      return;
    if (dt <= 0.0f)
      return;

    this->elapsed = std::min(this->elapsed + dt, this->duration);

    if (this->elapsed >= this->duration)
      this->state = State::Finished;
  }

  bool isActive() const { return this->state == State::Running; }

  float getProgress() const {
    if (this->state == State::Idle)
      return 0.0f;

    if (this->state == State::Finished)
      return 1.0f;

    return std::clamp(this->elapsed / this->duration, 0.0f, 1.0f);
  }

  T getValue() const {
    return Tween::interpolate(
        this->from, this->to, this->easing(this->getProgress()));
  }
};

} // namespace celeste::core
