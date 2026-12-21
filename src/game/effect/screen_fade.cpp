#include "game/effect/screen_fade.h"

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/canvas_space.h"
#include "engine/render/color.h"

#include <algorithm>
#include <utility>

namespace celeste::game {

using namespace celeste::render;

namespace {

constexpr int FADE_LAYER = 1000;
constexpr int FADE_ORDER = 0;

} // namespace

class ScreenFade::Overlay : public CanvasItem {
private:
  ScreenFade &owner;

public:
  explicit Overlay(ScreenFade &owner) : owner(owner) {
    this->setTopLevel(true);
    this->setLayer(FADE_LAYER);
    this->setOrder(FADE_ORDER);
  }

  void draw(Canvas2D &canvas) override {
    if (this->owner.alpha <= 0.0f)
      return;

    const View2D &view = canvas.getView();
    canvas.drawRect(0.0f, 0.0f, view.size.getX(), view.size.getY(),
                    Color::fromHex(0x000000, this->owner.alpha), 0);
  }
};

ScreenFade::ScreenFade(CanvasSpace &space)
    : overlay(std::make_unique<Overlay>(*this)) {
  this->overlay->attach(space);
}

ScreenFade::~ScreenFade() = default;

void ScreenFade::fadeTo(float alpha, float seconds,
                        std::function<void()> onComplete) {
  this->onComplete = std::move(onComplete);
  this->targetAlpha = std::clamp(alpha, 0.0f, 1.0f);
  this->fromAlpha = this->alpha;
  this->duration = seconds;
  this->elapsed = 0.0f;

  if (seconds > 0.0f) {
    this->running = true;
    return;
  }

  this->running = false;
  this->alpha = this->targetAlpha;
  this->fromAlpha = this->alpha;
  this->finish();
}

void ScreenFade::snapTo(float alpha) {
  this->running = false;
  this->alpha = std::clamp(alpha, 0.0f, 1.0f);
  this->fromAlpha = this->alpha;
  this->targetAlpha = this->alpha;
  this->duration = 0.0f;
  this->elapsed = 0.0f;
  this->onComplete = nullptr;
}

void ScreenFade::finish() {
  std::function<void()> callback = std::move(this->onComplete);
  this->onComplete = nullptr;
  if (callback != nullptr)
    callback();
}

void ScreenFade::update(float delta) {
  if (!this->running)
    return;

  this->elapsed += delta;
  const float progress = std::min(1.0f, this->elapsed / this->duration);
  this->alpha =
      this->fromAlpha + (this->targetAlpha - this->fromAlpha) * progress;

  if (progress < 1.0f)
    return;

  this->alpha = this->targetAlpha;
  this->running = false;
  this->finish();
}

} // namespace celeste::game
