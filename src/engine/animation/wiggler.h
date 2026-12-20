#pragma once

#include <cmath>

namespace celeste::animation {

class Wiggler {
private:
  float counter = 0.0f;
  float sineCounter = 0.0f;
  float increment = 0.0f;
  float sineAdd = 0.0f;
  float value = 0.0f;
  bool active = false;

public:
  void configure(float duration, float frequency) {
    if (duration <= 0.0f)
      return;

    this->increment = 1.0f / duration;
    this->sineAdd = 6.28318530718f * frequency;
  }

  void start() {
    this->counter = 1.0f;
    this->sineCounter = 0.0f;
    this->value = 1.0f;
    this->active = true;
  }

  void update(float dt) {
    if (!this->active)
      return;

    this->sineCounter += this->sineAdd * dt;
    this->counter -= this->increment * dt;
    if (this->counter <= 0.0f) {
      this->counter = 0.0f;
      this->active = false;
    }

    this->value = std::cos(this->sineCounter) * this->counter;
  }

  float getValue() const { return this->value; }
};

} // namespace celeste::animation
