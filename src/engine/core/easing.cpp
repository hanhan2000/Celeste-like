#include "engine/core/easing.h"

#include <cmath>

namespace celeste::core {

float Easing::linear(float progress) { return progress; }

float Easing::cubicIn(float progress) {
  return progress * progress * progress;
}

float Easing::cubicOut(float progress) {
  const float inverse = 1.0f - progress;
  return 1.0f - inverse * inverse * inverse;
}

float Easing::quadOut(float progress) {
  const float inverse = 1.0f - progress;
  return 1.0f - inverse * inverse;
}

float Easing::cubicInOut(float progress) {
  if (progress < 0.5f)
    return 4.0f * progress * progress * progress;

  const float inverse = -2.0f * progress + 2.0f;
  return 1.0f - inverse * inverse * inverse * 0.5f;
}

float Easing::sineInOut(float progress) {
  return -(std::cos(3.141592653589793f * progress) - 1.0f) * 0.5f;
}

} // namespace celeste::core
