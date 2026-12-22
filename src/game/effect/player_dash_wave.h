#pragma once

#include "engine/math/vec.h"
#include "engine/render/post_process.h"

#include <vector>

namespace celeste::game {

// dash 圆形波动的游戏状态：只产生当前帧的 burst 数据，渲染完全交给引擎后处理。
class PlayerDashWave {
public:
  static constexpr float DURATION = 0.4f;
  static constexpr float RADIUS_FROM = 8.0f;
  static constexpr float RADIUS_TO = 64.0f;
  static constexpr float ALPHA_FROM = 0.5f;
  static constexpr float ALPHA_TO = 0.0f;

private:
  struct Burst {
    math::Vec2 center;
    float elapsed = 0.0f;
  };

  std::vector<Burst> bursts;

public:
  void add(const math::Vec2 &center);
  void update(float dt);
  void clear();

  void fillBursts(std::vector<render::ScreenDistortionBurst> &out) const;
};

} // namespace celeste::game
