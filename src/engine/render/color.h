#pragma once

#include <algorithm>
#include <cstdint>

namespace celeste::render {

struct Color {
  float r = 1.0f;
  float g = 1.0f;
  float b = 1.0f;
  float a = 1.0f;

  static constexpr Color fromHex(std::uint32_t hex, float alpha = 1.0f) {
    return {
        static_cast<float>((hex >> 16) & 0xFF) / 255.0f,
        static_cast<float>((hex >> 8) & 0xFF) / 255.0f,
        static_cast<float>(hex & 0xFF) / 255.0f,
        alpha,
    };
  }

  Color lerp(const Color &to, float t) const {
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        this->r + (to.r - this->r) * t,
        this->g + (to.g - this->g) * t,
        this->b + (to.b - this->b) * t,
        this->a + (to.a - this->a) * t,
    };
  }

  Color withAlpha(float alpha) const {
    return {this->r, this->g, this->b, alpha};
  }

  static const Color WHITE;
};

inline constexpr Color Color::WHITE{1.0f, 1.0f, 1.0f, 1.0f};

} // namespace celeste::render
