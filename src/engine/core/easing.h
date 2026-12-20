#pragma once

namespace celeste::core {

class Easing {
public:
  using Function = float (*)(float);

  static float linear(float progress);
  static float cubicIn(float progress);
  static float cubicOut(float progress);
  static float cubicInOut(float progress);
};

} // namespace celeste::core
