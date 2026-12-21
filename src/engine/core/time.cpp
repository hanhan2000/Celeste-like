#include "time.h"

#include <algorithm>

namespace celeste::core {

void Time::tick(double rawNow) {
  if (!this->started) {
    this->started = true;
    this->last = rawNow;
    this->delta = 0.0f;
    return;
  }

  const float frameTime =
      std::max(0.0f, static_cast<float>(rawNow - this->last));
  this->last = rawNow;

  const float limit =
      this->fixedDelta * static_cast<float>(this->maxStepsPerFrame);
  this->delta = std::min(frameTime, limit);
  this->accumulator += this->delta;

  if (this->accumulator > limit)
    this->accumulator = limit;
}

bool Time::consumeFixedStep() {
  if (this->accumulator < this->fixedDelta)
    return false;

  this->accumulator -= this->fixedDelta;
  this->elapsed += this->fixedDelta;

  return true;
}

float Time::getDelta() const { return this->delta; }

float Time::getFixedDelta() const { return this->fixedDelta; }

float Time::getAlpha() const { return this->accumulator / this->fixedDelta; }

float Time::getElapsed() const {
  return static_cast<float>(this->elapsed + this->accumulator);
}

void Time::setRate(float value) {
  this->rate = std::max(value, 0.0f);
}

float Time::getRate() const { return this->rate; }

} // namespace celeste::core
