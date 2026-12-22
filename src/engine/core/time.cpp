#include "time.h"

#include <algorithm>

namespace celeste::core {

float Time::getFixedStepLimit() const {
  return this->fixedDelta * static_cast<float>(this->maxStepsPerFrame);
}

void Time::tick(double realNow) {
  this->simulationDelta = 0.0f;

  if (!this->started) {
    this->started = true;
    this->last = realNow;
    this->realDelta = 0.0f;
    return;
  }

  const float frameTime =
      std::max(0.0f, static_cast<float>(realNow - this->last));
  this->last = realNow;
  this->realDelta = std::min(frameTime, this->getFixedStepLimit());
}

void Time::advanceSimulation(float delta) {
  this->simulationDelta = std::max(delta, 0.0f);
  if (this->simulationDelta <= 0.0f)
    return;

  this->accumulator += this->simulationDelta;
  const float limit = this->getFixedStepLimit();
  if (this->accumulator > limit)
    this->accumulator = limit;
}

bool Time::consumeFixedStep() {
  if (this->accumulator < this->fixedDelta)
    return false;

  this->accumulator -= this->fixedDelta;
  return true;
}

float Time::getRealDelta() const { return this->realDelta; }

float Time::getFixedDelta() const { return this->fixedDelta; }

float Time::getSimulationDelta() const { return this->simulationDelta; }

float Time::getInterpolationAlpha() const {
  return std::clamp(this->accumulator / this->fixedDelta, 0.0f, 1.0f);
}

void Time::setTimeScale(float value) {
  this->timeScale = std::max(value, 0.0f);
}

float Time::getTimeScale() const { return this->timeScale; }

void Time::setFixedDelta(float value) {
  if (value <= 0.0f)
    return;

  this->fixedDelta = value;
  const float limit = this->getFixedStepLimit();
  if (this->accumulator > limit)
    this->accumulator = limit;
}

} // namespace celeste::core
