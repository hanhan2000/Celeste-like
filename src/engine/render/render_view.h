#pragma once

#include "engine/math/mat4.h"
#include "engine/math/vec.h"
#include "engine/math/vec.h"

struct View2D {
  Vec2 position;
  Vec2 size;
};

struct RenderView {
  Mat4 view;
  Mat4 projection;
  Vec3 position;
};
