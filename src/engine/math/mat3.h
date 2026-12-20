#pragma once

#include "engine/math/mat4.h"

namespace celeste::math {

struct Mat3 {
  float m[9] = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};

  static Mat3 normalMatrix(const Mat4 &model);

  const float *data() const { return this->m; }
};

} // namespace celeste::math
