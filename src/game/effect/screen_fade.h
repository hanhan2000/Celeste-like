#pragma once

#include <functional>
#include <memory>

namespace celeste::render {
class CanvasSpace;
} // namespace celeste::render

namespace celeste::game {

// 场景级黑幕叠加效果：只负责表现，切换时机由持有者编排。
class ScreenFade {
private:
  class Overlay;

  std::unique_ptr<Overlay> overlay;
  float alpha = 0.0f;
  float fromAlpha = 0.0f;
  float targetAlpha = 0.0f;
  float duration = 0.0f;
  float elapsed = 0.0f;
  bool running = false;
  std::function<void()> onComplete;

  void finish();

public:
  explicit ScreenFade(render::CanvasSpace &space);
  ~ScreenFade();

  ScreenFade(const ScreenFade &) = delete;
  ScreenFade &operator=(const ScreenFade &) = delete;

  void fadeTo(float alpha, float seconds,
              std::function<void()> onComplete = {});
  void snapTo(float alpha);
  void update(float delta);
};

} // namespace celeste::game
