#pragma once

class ShadowMap {
private:
  unsigned int fbo = 0;
  unsigned int depthTexture = 0;
  int size = 0;

public:
  ShadowMap() = default;
  ~ShadowMap() { this->destroy(); }

  ShadowMap(const ShadowMap &) = delete;
  ShadowMap &operator=(const ShadowMap &) = delete;

  bool create(int size);
  void destroy();

  void bind() const;
  void unbind() const;

  unsigned int getDepthTexture() const { return this->depthTexture; }
  int getSize() const { return this->size; }
};
