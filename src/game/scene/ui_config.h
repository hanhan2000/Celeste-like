#pragma once

#include "engine/render/viewport.h"

namespace celeste::game {

inline render::ViewportConfig makeUiViewport() {
  return render::ViewportConfig{
      .width = 1920,
      .height = 1080,
      .pixelSnap = true,
      .fit = render::ViewportConfig::Fit::CONTINUOUS,
      .filter = render::ViewportConfig::Filter::LINEAR,
  };
}

} // namespace celeste::game
