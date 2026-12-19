#pragma once

class RenderSpace;
class Canvas2D;

class CanvasItem {
private:
  RenderSpace *space = nullptr;
  bool visible = true;
  bool topLevel = false;
  int layer = 0;
  int order = 0;

public:
  virtual ~CanvasItem();

  CanvasItem(const CanvasItem &) = delete;
  CanvasItem &operator=(const CanvasItem &) = delete;

  void attach(RenderSpace &space);
  void detach();

  bool isAttached() const { return this->space != nullptr; }

  bool isVisible() const { return this->visible; }
  void setVisible(bool visible) { this->visible = visible; }

  bool isTopLevel() const { return this->topLevel; }
  void setTopLevel(bool topLevel) { this->topLevel = topLevel; }

  int getLayer() const { return this->layer; }
  void setLayer(int layer) { this->layer = layer; }

  int getOrder() const { return this->order; }
  void setOrder(int order) { this->order = order; }

  virtual void draw(Canvas2D &canvas) = 0;

protected:
  CanvasItem() = default;
};
