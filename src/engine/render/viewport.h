#pragma once

#include "engine/render/render_target.h"

namespace celeste::rhi {
class RenderDevice;
}

namespace celeste::render {

struct ViewportConfig {
  int width = 1920;
  int height = 1080;

  bool pixelSnap = true;

  enum class Fit {
    INTEGER_SCALE,
    CONTINUOUS,
  } fit = Fit::INTEGER_SCALE;

  enum class Filter {
    NEAREST,
    LINEAR,
  } filter = Filter::NEAREST;
};

class Viewport {
protected:
  ViewportConfig config;
  RenderTarget target;

public:
  virtual ~Viewport() = default;

  virtual bool init(rhi::RenderDevice &device,
                    const ViewportConfig &config) = 0;

  const ViewportConfig &getConfig() const { return this->config; }

  virtual RenderTarget *getTarget() = 0;

  virtual void getScreenRect(int frameBufferWidth, int frameBufferHeight,
                             float &x, float &y, float &width,
                             float &height) const = 0;
};

class SimpleTargetViewport : public Viewport {
public:
  bool init(rhi::RenderDevice &device, const ViewportConfig &config) override;

  RenderTarget *getTarget() override { return &this->target; }

  void getScreenRect(int frameBufferWidth, int frameBufferHeight, float &x,
                     float &y, float &width, float &height) const override;
};

} // namespace celeste::render
