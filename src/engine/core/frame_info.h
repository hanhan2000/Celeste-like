#pragma once

namespace celeste::core {

struct FrameInfo {
  // 本渲染帧的真实时间间隔，不受时间缩放和暂停影响
  float realDelta = 0.0f;

  // 本渲染帧按 timeScale 缩放后的模拟时间；暂停时为 0
  float simulationDelta = 0.0f;

  // 固定模拟步之间的渲染插值进度
  float interpolationAlpha = 0.0f;
};

} // namespace celeste::core
