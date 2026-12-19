#include "viewport.h"
#include "engine/physics/vec.h"
#include <cmath>
#include <cstdio>

bool SimpleTargetViewport::init(const ViewportConfig &config, Window &window,
                                Renderer &renderer) {
  this->config = config;
  this->window = &window;
  this->renderer = &renderer;

  this->size =
      Vec2(static_cast<float>(config.width), static_cast<float>(config.height));

  if (!this->config.useRenderTarget)
    return true;

  if (!this->target.create(config.width, config.height,
                           config.filter == ViewportConfig::Filter::LINEAR)) {
    std::fprintf(stderr, "Viewport 渲染目标创建失败: %dx%d\n", config.width,
                 config.height);
    return false;
  }

  this->renderScale = static_cast<float>(this->target.getWidth()) /
                      static_cast<float>(config.width);

  return true;
}

void SimpleTargetViewport::bind() {
  if (!this->config.useRenderTarget)
    return;

  this->target.bind();
  this->renderer->begin(this->target.getWidth(), this->target.getHeight());
}

void SimpleTargetViewport::unbind() {
  if (!this->config.useRenderTarget)
    return;

  this->target.unbind();

  int fbw = 0;
  int fbh = 0;
  this->window->getFrameBufferSize(fbw, fbh);

  this->renderer->begin(fbw, fbh);

  const float scaleX = static_cast<float>(fbw) / this->target.getWidth();
  const float scaleY = static_cast<float>(fbh) / this->target.getHeight();

  float scale = scaleX < scaleY ? scaleX : scaleY;

  if (this->config.fit == ViewportConfig::Fit::INTEGER_SCALE) {
    scale = std::floor(scale);
    if (scale < 1.0f)
      scale = 1.0f;
  }

  const float drawWidth = this->target.getWidth() * scale;
  const float drawHeight = this->target.getHeight() * scale;

  this->renderer->drawFrame(this->target, (fbw - drawWidth) * .5f,
                            (fbh - drawHeight) * .5f, drawWidth, drawHeight);

  this->renderer->flush();
}

const Vec2 &SimpleTargetViewport::getSize() const { return this->size; }
