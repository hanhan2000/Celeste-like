#pragma once

#include "engine/render/blend_mode.h"

namespace celeste::render {

class RenderSpace;
class Canvas2D;

class CanvasItem {
private:
  RenderSpace *space = nullptr;
  bool visible = true;
  bool topLevel = false;
  int layer = 0;
  int order = 0;
  BlendMode blendMode = BlendMode::Alpha;

public:
  virtual ~CanvasItem();

  CanvasItem(const CanvasItem &) = delete;
  CanvasItem &operator=(const CanvasItem &) = delete;

  void attach(RenderSpace &space);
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

  virtual void draw(Canvas2D &canvas) = 0;

protected:
  CanvasItem() = default;
};

} // namespace celeste::render
