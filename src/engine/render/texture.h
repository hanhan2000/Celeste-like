#pragma once

#include "engine/asset/asset.h"
#include "engine/render/render_resource_api.h"
#include "engine/render/render_resource_id.h"

namespace celeste::render {

class Texture : public asset::Asset {
private:
  render::RenderResourceApi *resources = nullptr;
  render::TextureResourceId resourceId;

  int width = 0;
  int height = 0;
  bool repeat = false;
  bool linear = false;

  void updateSampler();

public:
  static constexpr const char *TYPE_NAME = "texture";

  Texture() = default;
  ~Texture() override;

  Texture(const Texture &) = delete;
  Texture &operator=(const Texture &) = delete;

  render::TextureResourceId getRenderResourceId() const {
    return this->resourceId;
  }

  int getWidth() const { return this->width; }

  int getHeight() const { return this->height; }

  void setWrap(bool repeat);
  void setLinear(bool linear);

  bool create(render::RenderResourceApi &resources, int width, int height,
              const unsigned char *pixels);
};

class Subtexture {
private:
  Texture *texture = nullptr;

  float x = 0.0f, y = 0.0f;
  float width = 0.0f, height = 0.0f;

  float offsetX = 0.0f, offsetY = 0.0f;

  float sourceWidth = 0.0f, sourceHeight = 0.0f;

public:
  Subtexture() = default;

  Subtexture(Texture *texture, float sourceWidth, float sourceHeight,
             float width, float height, float x = 0.0f, float y = 0.0f)
      : texture(texture), sourceWidth(sourceWidth), sourceHeight(sourceHeight),
        width(width), height(height), x(x), y(y) {}

  Texture *getTexture() const { return this->texture; }

  float getX() const { return this->x; }
  void setX(float x) { this->x = x; }

  float getY() const { return this->y; }
  void setY(float y) { this->y = y; }

  float getOffsetX() const { return this->offsetX; }
  void setOffsetX(float offsetX) { this->offsetX = offsetX; }

  float getOffsetY() const { return this->offsetY; }
  void setOffsetY(float offsetY) { this->offsetY = offsetY; }

  float getWidth() const { return this->width; }
  void setWidth(float width) { this->width = width; }

  float getHeight() const { return this->height; }
  void setHeight(float height) { this->height = height; }

  float getSourceWidth() const { return this->sourceWidth; }
  void setSourceWidth(float sourceWidth) { this->sourceWidth = sourceWidth; }

  float getSourceHeight() const { return this->sourceHeight; }
  void setSourceHeight(float sourceHeight) {
    this->sourceHeight = sourceHeight;
  }

  bool isEmpty() const { return this->texture == nullptr; }
};

} // namespace celeste::render
