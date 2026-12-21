#pragma once

#include "engine/service/service.h"

namespace celeste::core {

class Time : public service::Service {
private:
  bool started = false;

  double last = 0.0;

  double delta = 0.0;
  float fixedDelta = 1.0f / 60.0f;
  float accumulator = 0.0f;

  int maxStepsPerFrame = 5;

  double elapsed = 0.0;

  float rate = 1.0f;

public:
  void tick(double rawNow);

  bool consumeFixedStep();

  float getDelta() const;

  float getFixedDelta() const;

  float getAlpha() const;

  float getElapsed() const;

  void setRate(float value);

  float getRate() const;
};

} // namespace celeste::core
