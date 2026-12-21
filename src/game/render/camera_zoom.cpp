#include "game/render/camera_zoom.h"

#include "engine/core/easing.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::math;

namespace {

const Vec2 DEFAULT_FOCUS{160.0f, 90.0f};

} // namespace

void CameraZoom::zoomTo(const Vec2 &focus, float zoom, float duration) {
  this->fromZoom = this->zoom;
  this->targetZoom = zoom;

  this->focus = focus;
  this->fromFocus = focus;
  this->targetFocus = focus;

  this->elapsed = 0.0f;
  this->duration = duration;
  this->active = duration > 0.0f;
  this->resetFocusAtEnd = false;

  if (!this->active)
    this->zoom = zoom;
}

void CameraZoom::zoomAcross(const Vec2 &focus, float zoom, float duration) {
  this->fromZoom = this->zoom;
  this->targetZoom = zoom;
  this->fromFocus = this->focus;
  this->targetFocus = focus;

  this->elapsed = 0.0f;
  this->duration = duration;
  this->active = duration > 0.0f;
  this->resetFocusAtEnd = false;

  if (this->active)
    return;

  this->zoom = zoom;
  this->focus = focus;
}

void CameraZoom::zoomBack(float duration) {
  this->fromZoom = this->zoom;
  this->targetZoom = 1.0f;
  this->fromFocus = this->focus;
  this->targetFocus = this->focus;

  this->elapsed = 0.0f;
  this->duration = duration;
  this->active = duration > 0.0f;
  this->resetFocusAtEnd = true;

  if (!this->active)
    this->reset();
}

void CameraZoom::reset() {
  this->zoom = 1.0f;
  this->fromZoom = 1.0f;
  this->targetZoom = 1.0f;

  this->focus = DEFAULT_FOCUS;
  this->fromFocus = DEFAULT_FOCUS;
  this->targetFocus = DEFAULT_FOCUS;

  this->elapsed = 0.0f;
  this->duration = 0.0f;
  this->active = false;
  this->resetFocusAtEnd = false;
}

void CameraZoom::update(float delta) {
  if (!this->active)
    return;

  this->elapsed += delta;
  const float progress = this->duration > 0.0f
                             ? std::min(this->elapsed / this->duration, 1.0f)
                             : 1.0f;
  const float eased = Easing::sineInOut(progress);

  this->zoom = this->fromZoom + (this->targetZoom - this->fromZoom) * eased;
  this->focus =
      this->fromFocus + (this->targetFocus - this->fromFocus) * eased;

  if (progress < 1.0f)
    return;

  this->zoom = this->targetZoom;
  this->focus = this->targetFocus;
  this->active = false;

  if (!this->resetFocusAtEnd)
    return;

  this->focus = DEFAULT_FOCUS;
  this->fromFocus = this->focus;
  this->targetFocus = this->focus;
  this->resetFocusAtEnd = false;
}

} // namespace celeste::game
