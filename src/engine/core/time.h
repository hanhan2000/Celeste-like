#pragma once

#include "engine/service/service.h"

class Time : public Service {
private:
  bool started = false;

  double last = 0.0;

  double delta = 0.0;
  float fixedDelta = 1.0f / 60.0f;
  float accumulator = 0.0f;
  float timeScale = 1.0f;

  int maxStepsPerFrame = 5;
  int stepsThisFrame = 0;

public:
  void tick(double rawNow);

  bool consumeFixedStep();

  float getDelta() const;

  float getFixedDelta() const;
  void setFiexDelta(float fixedDelta);

  float getAlpha() const;

  float getTimeScale() const;
  void setTimeScale(float scale);

  void setMaxFrameTime(float t);
};
