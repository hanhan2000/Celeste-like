#pragma once

#include "engine/render/camera_effect.h"

#include <random>

namespace celeste::render {

// 相机空间的方向抖动：每 0.04s 重新采样偏移，幅度随剩余时间衰减。
class CameraShake final : public CameraEffect {
private:
  static constexpr float SAMPLE_INTERVAL = 0.04f;

  std::mt19937 random;

  math::Vec2 direction{};
  math::Vec2 offset{};

  int lastDirectionalShake = 0;
  float timer = 0.0f;
  float sampleTimer = 0.0f;
  bool directional = false;

public:
  explicit CameraShake(std::uint32_t seed = 0x5EED1234u) : random(seed) {}

  void shake(float seconds = 0.3f);

  void directionalShake(const math::Vec2 &direction, float seconds = 0.3f);

  void stop();

  void update(const core::FrameInfo &frame) override;

  void apply(View2D &view, ViewZoom &zoom) const override;

  const math::Vec2 &getOffset() const { return this->offset; }
};

} // namespace celeste::render
