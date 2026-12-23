#pragma once

#include "engine/math/vec.h"

namespace celeste::game {

struct MountainPose {
  math::Vec3 position;
  math::Vec3 target;
};

} // namespace celeste::game
