#pragma once

#include "engine/render/render_view.h"
#include "engine/render/viewport.h"

namespace celeste::render {

struct RenderGroup;
struct RenderGroupPacket;
struct ViewPacket;
struct WorldView;

// 一个渲染组的光栅化计划。view 是逻辑视图，rasterView 是对齐后的视图。
struct ViewRaster {
  bool subpixel = false;

  View2D view;
  View2D rasterView;
  View2D extractionView;

  math::Vec2 pixelSize{1.0f, 1.0f};
  int baseWidth = 0;
  int baseHeight = 0;
  int targetWidth = 0;
  int targetHeight = 0;
};

// 一个渲染组的最终 Present 取样窗口。source 单位为目标像素。
struct ViewPresent {
  PixelRect destination;
  PixelRect source;
};

ViewRaster resolveViewRaster(const WorldView &view, const RenderGroup &group,
                             const View2D &renderView,
                             const PixelRect *presentRect = nullptr);
ViewRaster resolveViewRaster(const ViewPacket &view,
                             const RenderGroupPacket &group,
                             const PixelRect *presentRect = nullptr);

ViewPresent resolveViewPresent(const ViewPacket &view,
                               const ViewRaster &raster,
                               const PixelRect &destination);

}
