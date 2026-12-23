#pragma once

#include "engine/core/easing.h"
#include "game/map/chapter_catalog.h"
#include "game/scene/overworld/chapter_select/chapter_select_types.h"

#include <cmath>

namespace celeste::game::chapter_select_layout {

inline constexpr float CENTER_X = 960.0f;
inline constexpr float ICON_SPACING = 132.0f;
inline constexpr float ICON_OFFSET = 80.0f;
inline constexpr float ICON_IDLE_Y = 130.0f;
inline constexpr float ICON_SELECTED_Y = 140.0f;
inline constexpr float ICON_HIDDEN_Y = -100.0f;
inline constexpr float ICON_IDLE_SIZE = 100.0f;
inline constexpr float ICON_SELECTED_SIZE = 144.0f;
inline constexpr float ICON_MOVE_SPEED = 2400.0f;
inline constexpr float ICON_SIZE_EASE_SPEED = 4.0f;
inline constexpr float ICON_ENTER_DURATION = 0.25f;
inline constexpr float ICON_ENTER_STAGGER = 0.01f;
inline constexpr float ICON_EXIT_DURATION = 0.25f;

inline constexpr float PANEL_OPEN_X = 1070.0f;
inline constexpr float PANEL_CLOSE_X = 2220.0f;
inline constexpr float PANEL_Y = 100.0f;
inline constexpr float PANEL_ICON_OFFSET_X = 690.0f;
inline constexpr float PANEL_ICON_OFFSET_Y = 86.0f;
inline constexpr float PANEL_CONTENT_X = 440.0f;
inline constexpr float PANEL_CARD_TOP_OFFSET_Y = -32.0f;
inline constexpr float PANEL_BASE_HEIGHT = 300.0f;
inline constexpr float PANEL_EXPANDED_HEIGHT = 540.0f;
inline constexpr float PANEL_TITLE_OFFSET_X = -60.0f;
inline constexpr float PANEL_EASE_SPEED = 4.0f;

inline constexpr float LOCKED_SHAKE_DURATION = 0.35f;
inline constexpr float FLIP_DURATION = 0.6f;
inline constexpr float SCARF_EASE_SPEED = 3.0f;
inline constexpr float SCARF_SEGMENT_HEIGHT = 2.0f;
inline constexpr float NEW_WIGGLE_INTERVAL = 1.5f;
inline constexpr float NEW_WIGGLE_DURATION = 0.8f;
inline constexpr float NEW_WIGGLE_HEIGHT = 30.0f;

inline float iconIdleX(int index, int selectedIndex) {
  float x = CENTER_X + static_cast<float>(index - selectedIndex) * ICON_SPACING;
  if (index < selectedIndex)
    x -= ICON_OFFSET;
  else if (index > selectedIndex)
    x += ICON_OFFSET;
  return x;
}

inline float iconIdleY(int index, int selectedIndex) {
  return index == selectedIndex ? ICON_SELECTED_Y : ICON_IDLE_Y;
}

inline float panelX(float panelEase) {
  return PANEL_CLOSE_X + (PANEL_OPEN_X - PANEL_CLOSE_X) *
                              core::Easing::cubicOut(panelEase);
}

inline float panelHeight(const ChapterData *chapter,
                         const ChapterPanelStats &stats) {
  if (chapter == nullptr || chapter->interlude)
    return PANEL_BASE_HEIGHT;
  return stats.completed ? PANEL_EXPANDED_HEIGHT : PANEL_BASE_HEIGHT;
}

inline float shakeOffset(float shakeTime) {
  if (shakeTime <= 0.0f)
    return 0.0f;

  const float percent = shakeTime / LOCKED_SHAKE_DURATION;
  return std::sin(percent * 40.0f) * 8.0f * percent;
}

} // namespace celeste::game::chapter_select_layout
