#include "engine/render/camera_effect.h"

namespace celeste::render {

void CameraEffectStack::update(const core::FrameInfo &frame) {
  for (const std::unique_ptr<CameraEffect> &effect : this->effects)
    if (effect != nullptr)
      effect->update(frame);
}

void CameraEffectStack::apply(View2D &view, ViewZoom &zoom) const {
  for (const std::unique_ptr<CameraEffect> &effect : this->effects)
    if (effect != nullptr)
      effect->apply(view, zoom);
}

} // namespace celeste::render
