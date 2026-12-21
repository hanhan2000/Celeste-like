#pragma once

#include "engine/render/canvas_space.h"
#include "engine/render/render_view.h"
#include "engine/render/viewport.h"

namespace celeste::render {

class CanvasLayer {
private:
  CanvasSpace canvasSpace;
  View2D view{{0.0f, 0.0f}, {1920.0f, 1080.0f}};
  ViewportConfig viewport;
  int layoutView = -1;
  bool visible = true;

public:
  CanvasLayer() = default;
  CanvasLayer(const CanvasLayer &) = delete;
  CanvasLayer &operator=(const CanvasLayer &) = delete;

  CanvasSpace &getCanvasSpace() { return this->canvasSpace; }
  const CanvasSpace &getCanvasSpace() const { return this->canvasSpace; }

  View2D &getView() { return this->view; }
  const View2D &getView() const { return this->view; }

  ViewportConfig &getViewport() { return this->viewport; }
  const ViewportConfig &getViewport() const { return this->viewport; }

  void setViewport(const ViewportConfig &config) {
    this->viewport = config;
    this->view = View2D{
        {0.0f, 0.0f},
        {static_cast<float>(config.width),
         static_cast<float>(config.height)}};
  }

  void setLayoutView(int viewIndex) { this->layoutView = viewIndex; }
  int getLayoutView() const { return this->layoutView; }

  bool isVisible() const { return this->visible; }
  void setVisible(bool visible) { this->visible = visible; }
};

} // namespace celeste::render
