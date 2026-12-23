#pragma once

#include <string>

namespace celeste::game {

inline constexpr int FILE_SELECT_SLOT_COUNT = 3;

struct FileSelectSlot {
  enum class Status {
    Empty,
    Ready,
    Corrupted,
  };

  Status status = Status::Empty;
  std::string playerName;
  std::string areaName;
  int deaths = 0;
  double playTimeSeconds = 0.0;
  bool assistMode = false;
  bool variantMode = false;
};

enum class FileSelectOverlay {
  None,
  Delete,
  Rename,
  Assist,
};

enum class FileSelectSlotAction {
  Continue,
  NewGame,
  Rename,
  Assist,
  Variant,
  Delete,
};

struct FileSelectButton {
  FileSelectSlotAction action = FileSelectSlotAction::Continue;
  std::string label;
  float scale = 1.0f;
};

struct FileSelectSlotVisual {
  float x = 0.0f;
  float y = 0.0f;
  float fromX = 0.0f;
  float fromY = 0.0f;
  float toX = 0.0f;
  float toY = 0.0f;
  float moveElapsed = 0.0f;
  float moveDuration = 0.0f;
  float moveDelay = 0.0f;

  float highlightEase = 0.0f;
  float highlightDelay = 0.0f;

  float selectedEase = 0.0f;
  float selectedFrom = 0.0f;
  float selectedTo = 0.0f;
  float selectedElapsed = 0.0f;
  float selectedDuration = 0.0f;

  bool visible = false;
};

} // namespace celeste::game
