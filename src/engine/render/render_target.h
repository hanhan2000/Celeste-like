#pragma once

class RenderTarget {
private:
  unsigned int fbo = 0;
  unsigned int colorTexture = 0;

  int width = 0;
  int height = 0;

public:
  RenderTarget() = default;
  ~RenderTarget() { this->destroy(); }

  RenderTarget(const RenderTarget &) = delete;
  RenderTarget &operator=(const RenderTarget &) = delete;

  bool create(int width, int height, bool linear = false);
  void destroy();

  void bind() const;
  void unbind();

  unsigned int getColorTexture() const { return this->colorTexture; }

  int getWidth() const { return this->width; }
  int getHeight() const { return this->height; }
};
