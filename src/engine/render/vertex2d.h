#pragma once

#include "engine/math/vec.h"
#include "engine/render/color.h"

namespace celeste::render {

struct Vertex2D {
  math::Vec2 position;
  Color color;
};

} // namespace celeste::render
