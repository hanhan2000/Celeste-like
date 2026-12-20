#pragma once

#include "engine/animation/animation.h"

#include <string>
#include <vector>

namespace celeste::animation {

struct AnimationState {
  std::string name;

  Animation *animation = nullptr;

  float speed = 1.0f;
};

enum class AnimationConditionOp {
  BOOL_TRUE,
  BOOL_FALSE,
  GREATER,
  LESS,
  TRIGGER
};

struct AnimationCondition {
  std::string parameter;

  AnimationConditionOp op;

  float value = 0.0f;
};

struct AnimationTransition {
  std::string from;

  std::string to;

  std::vector<AnimationCondition> conditions;
};

} // namespace celeste::animation
