#pragma once

#include "engine/render/canvas_space.h"

namespace celeste::render {

// 世界内容的显式渲染层，每个层拥有自己的 CanvasSpace 和后处理配置。
class RenderLayer {
private:
  CanvasSpace canvasSpace;
  bool visible = true;

public:
  RenderLayer() = default;
  RenderLayer(const RenderLayer &) = delete;
  RenderLayer &operator=(const RenderLayer &) = delete;

  CanvasSpace &getCanvasSpace() { return this->canvasSpace; }
  const CanvasSpace &getCanvasSpace() const { return this->canvasSpace; }

  bool isVisible() const { return this->visible; }
  void setVisible(bool visible) { this->visible = visible; }
};

} // namespace celeste::render
