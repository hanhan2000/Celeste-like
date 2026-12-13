#include "time.h"
#include <algorithm>

void Time::tick(double rawNow) {
  if (!this->started) {
    this->started = true;
    this->last = rawNow;
    this->delta = 0.0f;
    return;
  }

  const float frameTime = static_cast<float>(rawNow - this->last);
  this->last = rawNow;

  this->delta = frameTime;
  this->accumulator += frameTime;

  const float limit =
      this->fixedDelta * static_cast<float>(this->maxStepsPerFrame);

  if (this->accumulator > limit)
    this->accumulator = limit;
}

bool Time::consumeFixedStep() {
  if (this->accumulator < this->fixedDelta)
    return false;

  this->accumulator -= this->fixedDelta;

  return true;
}

float Time::getDelta() const { return this->delta; }

float Time::getFixedDelta() const { return this->fixedDelta; }

void Time::setFiexDelta(float fixedDelta) {
  this->fixedDelta = std::max(fixedDelta, 0.0001f);
}

float Time::getAlpha() const { return this->accumulator / this->fixedDelta; }

float Time::getTimeScale() const { return this->timeScale; }

void Time::setTimeScale(float scale) {
  this->timeScale = std::max(scale, 0.0f);
}
