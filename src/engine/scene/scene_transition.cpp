#include "engine/scene/scene_transition.h"

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/color.h"
#include "engine/render/render_space.h"

#include <algorithm>

namespace celeste::scene {

using namespace celeste::render;

class FadeTransition::Overlay : public CanvasItem {
private:
  FadeTransition &owner;

public:
  explicit Overlay(FadeTransition &owner) : owner(owner) {
    this->setTopLevel(true);
  }

  void draw(Canvas2D &canvas) override {
    if (this->owner.alpha <= 0.0f)
      return;

    canvas.drawRect(0.0f, 0.0f, this->owner.width, this->owner.height,
                    Color::fromHex(0x000000, this->owner.alpha), 0);
  }
};

FadeTransition::FadeTransition(RenderSpace &space, int layer, int order)
    : space(space), layer(layer), order(order),
      overlay(std::make_unique<Overlay>(*this)) {
  this->overlay->setLayer(this->layer);
  this->overlay->setOrder(this->order);
  this->overlay->attach(this->space);
}

FadeTransition::~FadeTransition() = default;

void FadeTransition::setViewportSize(int width, int height) {
  this->width = static_cast<float>(width);
  this->height = static_cast<float>(height);
}

void FadeTransition::fadeTo(float alpha, float seconds) {
  if (seconds <= 0.0f) {
    this->snapTo(alpha);
    return;
  }

  this->fromAlpha = this->alpha;
  this->targetAlpha = std::clamp(alpha, 0.0f, 1.0f);
  this->duration = seconds;
  this->elapsed = 0.0f;
  this->running = true;
}

void FadeTransition::snapTo(float alpha) {
  this->alpha = std::clamp(alpha, 0.0f, 1.0f);
  this->fromAlpha = this->alpha;
  this->targetAlpha = this->alpha;
  this->duration = 0.0f;
  this->elapsed = 0.0f;
  this->running = false;
}

void FadeTransition::update(float delta) {
  if (!this->running)
    return;

  this->elapsed += delta;
  const float progress = std::min(1.0f, this->elapsed / this->duration);
  this->alpha =
      this->fromAlpha + (this->targetAlpha - this->fromAlpha) * progress;

  if (progress >= 1.0f) {
    this->alpha = this->targetAlpha;
    this->running = false;
  }
}

} // namespace celeste::scene
