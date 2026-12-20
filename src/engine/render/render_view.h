#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"

namespace celeste::render {

struct View2D {
  math::Vec2 position;
  math::Vec2 size;
};

struct RenderView {
  math::Mat4 view;
  math::Mat4 projection;
  math::Vec3 position;
};

struct RenderViews {
  View2D view2D;
  RenderView view3D;
};

} // namespace celeste::render
