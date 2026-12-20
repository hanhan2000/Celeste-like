#pragma once

#include <memory>

namespace celeste::render {
class RenderSpace;
}

namespace celeste::scene {

struct SceneTransitionSpec {
  float fadeOutSeconds = 0.3f;
  float fadeInSeconds = 0.3f;
};

class FadeTransition {
private:
  class Overlay;

  render::RenderSpace &space;
  int layer;
  int order;
  float width = 0.0f;
  float height = 0.0f;
  float alpha = 0.0f;
  float fromAlpha = 0.0f;
  float targetAlpha = 0.0f;
  float duration = 0.0f;
  float elapsed = 0.0f;
  bool running = false;
  std::unique_ptr<Overlay> overlay;

public:
  FadeTransition(render::RenderSpace &space, int layer, int order);
  ~FadeTransition();

  FadeTransition(const FadeTransition &) = delete;
  FadeTransition &operator=(const FadeTransition &) = delete;

  void setViewportSize(int width, int height);
  void fadeTo(float alpha, float seconds);
  void snapTo(float alpha);
  void update(float delta);

  bool isRunning() const { return this->running; }
};

} // namespace celeste::scene
