#pragma once

#include "engine/math/vec.h"
#include "engine/render/render_target.h"
#include "engine/window/window.h"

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
  Window *window = nullptr;

  RenderTarget target;

  float renderScale = 1.0f;
  Vec2 size;

public:
  virtual ~Viewport() = default;

  virtual bool init(const ViewportConfig &config, Window &window) = 0;

  ViewportConfig &getConfig() { return this->config; }
  const ViewportConfig &getConfig() const { return this->config; }

  virtual const Vec2 &getSize() const = 0;
  virtual float getRenderScale() const = 0;

  virtual RenderTarget *getTarget() = 0;

  virtual void getScreenRect(int frameBufferWidth, int frameBufferHeight,
                             float &x, float &y, float &width,
                             float &height) const = 0;
};

class SimpleTargetViewport : public Viewport {
public:
  bool init(const ViewportConfig &config, Window &window) override;

  const Vec2 &getSize() const override;

  float getRenderScale() const override { return this->renderScale; }

  RenderTarget *getTarget() override { return &this->target; }

  void getScreenRect(int frameBufferWidth, int frameBufferHeight, float &x,
                     float &y, float &width, float &height) const override;
};
