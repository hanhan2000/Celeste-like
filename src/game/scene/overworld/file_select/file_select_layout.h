#pragma once

namespace celeste::game::file_select_layout {

inline constexpr float SCREEN_WIDTH = 1920.0f;
inline constexpr float SCREEN_HEIGHT = 1080.0f;
inline constexpr float CENTER_X = 960.0f;
inline constexpr float CENTER_Y = 540.0f;
inline constexpr float IDLE_SPACING = 310.0f;
inline constexpr float SELECTED_Y = 440.0f;

inline float idleY(int index) {
  return CENTER_Y + IDLE_SPACING * static_cast<float>(index - 1);
}

} // namespace celeste::game::file_select_layout
