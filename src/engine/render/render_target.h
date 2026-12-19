#pragma once

enum class RenderTargetFormat {
  RGBA8,
  RGBA16F,
};

struct RenderTargetConfig {
  int width = 0;
  int height = 0;
  RenderTargetFormat format = RenderTargetFormat::RGBA8;
  bool depth = false;
  bool linear = false;
};

class RenderTarget {
private:
  unsigned int fbo = 0;
  unsigned int colorTexture = 0;
  unsigned int depthBuffer = 0;

  int width = 0;
  int height = 0;

public:
  RenderTarget() = default;
  ~RenderTarget() { this->destroy(); }

  RenderTarget(const RenderTarget &) = delete;
  RenderTarget &operator=(const RenderTarget &) = delete;

  bool create(const RenderTargetConfig &config);
  void destroy();

  void bind() const;
  void unbind();

  unsigned int getColorTexture() const { return this->colorTexture; }

  int getWidth() const { return this->width; }
  int getHeight() const { return this->height; }
};
