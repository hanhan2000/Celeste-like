#include "viewport.h"

#include <cmath>
#include <cstdio>

bool SimpleTargetViewport::init(const ViewportConfig &config, Window &window) {
  this->config = config;
  this->window = &window;

  this->size =
      Vec2(static_cast<float>(config.width), static_cast<float>(config.height));

  const RenderTargetConfig targetConfig{
      config.width,
      config.height,
      RenderTargetFormat::RGBA8,
      false,
      config.filter == ViewportConfig::Filter::LINEAR,
  };

  if (!this->target.create(targetConfig)) {
    std::fprintf(stderr, "Viewport 渲染目标创建失败: %dx%d\n", config.width,
                 config.height);
    return false;
  }

  this->renderScale =
      static_cast<float>(this->target.getWidth()) /
      static_cast<float>(config.width);

  return true;
}

void SimpleTargetViewport::getScreenRect(int frameBufferWidth,
                                         int frameBufferHeight, float &x,
                                         float &y, float &width,
                                         float &height) const {
  const float scaleX =
      static_cast<float>(frameBufferWidth) / this->target.getWidth();
  const float scaleY =
      static_cast<float>(frameBufferHeight) / this->target.getHeight();

  float scale = scaleX < scaleY ? scaleX : scaleY;

  if (this->config.fit == ViewportConfig::Fit::INTEGER_SCALE) {
    scale = std::floor(scale);
    if (scale < 1.0f)
      scale = 1.0f;
  }

  width = this->target.getWidth() * scale;
  height = this->target.getHeight() * scale;
  x = (static_cast<float>(frameBufferWidth) - width) * 0.5f;
  y = (static_cast<float>(frameBufferHeight) - height) * 0.5f;
}

const Vec2 &SimpleTargetViewport::getSize() const { return this->size; }
