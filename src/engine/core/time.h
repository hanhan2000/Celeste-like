#pragma once

#include "engine/service/service.h"

namespace celeste::core {

class Time : public service::Service {
private:
  bool started = false;

  double last = 0.0;

  float realDelta = 0.0f;
  float simulationDelta = 0.0f;
  float fixedDelta = 1.0f / 60.0f;
  float accumulator = 0.0f;

  int maxStepsPerFrame = 5;

  float timeScale = 1.0f;

  float getFixedStepLimit() const;

public:
  // 每渲染帧推进真实时间，并重置本帧模拟时间统计
  void tick(double realNow);

  // 向模拟时钟注入本帧按 timeScale 缩放后的时间
  void advanceSimulation(float delta);

  // 固定模拟步调度
  bool consumeFixedStep();

  float getRealDelta() const;
  float getFixedDelta() const;
  float getSimulationDelta() const;
  float getInterpolationAlpha() const;

  void setTimeScale(float value);
  float getTimeScale() const;

  void setFixedDelta(float value);
};

} // namespace celeste::core
