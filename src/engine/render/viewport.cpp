#include "engine/render/viewport.h"

#include <algorithm>
#include <cmath>

namespace celeste::render {

PixelRect getPresentRect(const ViewportConfig &config,
                         const PixelRect &layout) {
  const float areaX = layout.x + config.outputArea.x * layout.width;
  const float areaY = layout.y + config.outputArea.y * layout.height;
  const float areaW = config.outputArea.width * layout.width;
  const float areaH = config.outputArea.height * layout.height;

  if (config.width <= 0 || config.height <= 0)
    return {areaX, areaY, 0.0f, 0.0f};

  if (config.fit == ViewportConfig::Fit::STRETCH)
    return {areaX, areaY, areaW, areaH};

  const float scaleX = areaW / static_cast<float>(config.width);
  const float scaleY = areaH / static_cast<float>(config.height);
  float scale = std::min(scaleX, scaleY);

  if (config.fit == ViewportConfig::Fit::INTEGER_SCALE) {
    scale = std::floor(scale);
    if (scale < 1.0f)
      scale = 1.0f;
  }

  const float width = static_cast<float>(config.width) * scale;
  const float height = static_cast<float>(config.height) * scale;
  return {areaX + (areaW - width) * 0.5f,
          areaY + (areaH - height) * 0.5f,
          width, height};
}

} // namespace celeste::render
