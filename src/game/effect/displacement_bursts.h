#pragma once

#include "engine/math/vec.h"
#include "engine/render/post_process.h"

#include <vector>

namespace celeste::game {

// 圆形画面扰动：只保存 burst 状态，当前帧数据交给引擎后处理。
class DisplacementBursts {
private:
  struct Burst {
    math::Vec2 center;
    float elapsed = 0.0f;
    float duration = 0.0f;
    float radiusFrom = 0.0f;
    float radiusTo = 0.0f;
    float alphaFrom = 0.0f;
  };

  std::vector<Burst> bursts;

public:
  void add(const math::Vec2 &center, float duration, float radiusFrom,
           float radiusTo, float alphaFrom);

  void update(float dt);

  void clear();

  void appendBursts(std::vector<render::ScreenDistortionBurst> &out) const;
};

} // namespace celeste::game
