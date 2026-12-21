#pragma once

#include "engine/render/blend_mode.h"

namespace celeste::render {

class CanvasSpace;
class Canvas2D;

struct ClipRect {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
};

class CanvasItem {
private:
  CanvasSpace *space = nullptr;
  bool visible = true;
  bool topLevel = false;
  int layer = 0;
  int order = 0;
  BlendMode blendMode = BlendMode::Alpha;
  bool clipEnabled = false;
  ClipRect clipRect;
  bool snapToRenderTarget = false;

public:
  virtual ~CanvasItem();

  CanvasItem(const CanvasItem &) = delete;
  CanvasItem &operator=(const CanvasItem &) = delete;

  void attach(CanvasSpace &space);
  void detach();

  bool isVisible() const { return this->visible; }
  void setVisible(bool visible) { this->visible = visible; }

  bool isTopLevel() const { return this->topLevel; }
  void setTopLevel(bool topLevel) { this->topLevel = topLevel; }

  int getLayer() const { return this->layer; }
  void setLayer(int layer) { this->layer = layer; }

  int getOrder() const { return this->order; }
  void setOrder(int order) { this->order = order; }

  BlendMode getBlendMode() const { return this->blendMode; }
  void setBlendMode(BlendMode blendMode) { this->blendMode = blendMode; }

  void setClipRect(float x, float y, float width, float height) {
    this->clipEnabled = true;
    this->clipRect = ClipRect{x, y, width, height};
  }

  void clearClipRect() { this->clipEnabled = false; }

  bool hasClipRect() const { return this->clipEnabled; }

  const ClipRect &getClipRect() const { return this->clipRect; }

  bool isSnapToRenderTarget() const { return this->snapToRenderTarget; }

  void setSnapToRenderTarget(bool snapToRenderTarget) {
    this->snapToRenderTarget = snapToRenderTarget;
  }

  virtual void draw(Canvas2D &canvas) = 0;

protected:
  CanvasItem() = default;
};

} // namespace celeste::render
