#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"

#include <cmath>

namespace celeste::render {

// 2D 世界视图：渲染到 View target 时使用的相机视野。
struct View2D {
  math::Vec2 position;
  math::Vec2 size;
};

// 将 2D 视图原点对齐到渲染目标像素网格。
inline View2D snapView2D(const View2D &view, bool pixelSnap,
                         float snapScale = 1.0f) {
  if (!pixelSnap)
    return view;

  const float scale = snapScale > 0.0f ? snapScale : 1.0f;
  return View2D{
      {std::floor(view.position.getX() * scale) / scale,
       std::floor(view.position.getY() * scale) / scale},
      view.size,
  };
}

// 3D 视图。
struct View3D {
  math::Mat4 view;
  math::Mat4 projection;
  math::Vec3 position;
};

// View 呈现缩放：作用于已经渲染好的世界目标，不影响 CanvasLayer。
// focus 为视图空间坐标，原点在视图左上角，范围与 view2D.size 一致。
// targetScale 为本次缩放的参考目标倍率，用于确定缩放过程中取样窗口的位置。
struct ViewZoom {
  float scale = 1.0f;
  float targetScale = 1.0f;
  math::Vec2 focus;
};

// 画布逻辑坐标 -> 目标像素坐标的变换。
struct CanvasTransform {
  float scaleX = 1.0f;
  float scaleY = 1.0f;
  float offsetX = 0.0f;
  float offsetY = 0.0f;
};

} // namespace celeste::render
