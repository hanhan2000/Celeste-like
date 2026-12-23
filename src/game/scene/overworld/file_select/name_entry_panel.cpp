#include "game/scene/overworld/file_select/name_entry_panel.h"

#include "engine/core/easing.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "game/ui/ui_draw.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <utility>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::render;

namespace {

constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;

constexpr float PANEL_LEFT = 360.0f;
constexpr float PANEL_TOP = 120.0f;
constexpr float PANEL_WIDTH = 1200.0f;
constexpr float PANEL_HEIGHT = 840.0f;
constexpr float PANEL_BORDER = 3.0f;

constexpr float NAME_LABEL_X = 430.0f;
constexpr float NAME_TEXT_X = 540.0f;
constexpr float NAME_CENTER_Y = 215.0f;
constexpr float NAME_SCALE = 1.15f;
constexpr float NAME_LABEL_SCALE = 0.75f;
constexpr float NAME_UNDERLINE_Y = 272.0f;
constexpr float NAME_UNDERLINE_RIGHT = 1490.0f;
constexpr float NAME_UNDERLINE_THICKNESS = 3.0f;
constexpr float CARET_WIDTH = 4.0f;
constexpr float CARET_HEIGHT = 52.0f;
constexpr float CARET_INTERVAL = 0.8f;
constexpr float CARET_VISIBLE_TIME = 0.5f;

constexpr float GRID_CENTER_X = 960.0f;
constexpr float GRID_COLUMN_SPACING = 68.0f;
constexpr std::array<float, 2> GRID_ROW_Y{390.0f, 490.0f};
constexpr float GRID_SCALE = 1.0f;
constexpr float GRID_SELECTED_SCALE = 1.2f;
constexpr float WIGGLE_DISTANCE = 8.0f;

constexpr float OPTION_CENTER_Y = 650.0f;
constexpr float OPTION_SCALE = 0.75f;
constexpr std::array<float, 4> OPTION_CENTER_X{600.0f, 840.0f, 1080.0f, 1320.0f};

constexpr float HINT_CENTER_Y = 860.0f;
constexpr float HINT_SCALE = 0.55f;

constexpr float OPEN_SPEED = 4.0f;
constexpr float WIGGLE_DURATION = 0.25f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float SELECTION_FLASH_INTERVAL = 0.1f;

constexpr std::array<std::string_view, 2> LETTERS{
    "ABCDEFGHIJKLM",
    "NOPQRSTUVWXYZ",
};
constexpr std::array<const char *, 4> OPTION_LABELS{
    "取消",
    "空格",
    "退格",
    "完成",
};

const Color DIM_COLOR = Color::fromHex(0x000000);
const Color PANEL_COLOR = Color::fromHex(0x0A0E1A);
const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);
const Color DISABLED_COLOR = Color::fromHex(0x6E7080);

Color getSelectionColor(float time) {
  const float phase = std::fmod(time, SELECTION_FLASH_INTERVAL * 2.0f);
  return phase >= SELECTION_FLASH_INTERVAL ? SELECTED_COLOR_B
                                           : SELECTED_COLOR_A;
}

void drawOutline(Canvas2D &canvas, float x, float y, float width, float height,
                 float thickness, const Color &color) {
  canvas.drawRect(x, y, width, thickness, color, UI_DEPTH);
  canvas.drawRect(x, y + height - thickness, width, thickness, color, UI_DEPTH);
  canvas.drawRect(x, y, thickness, height, color, UI_DEPTH);
  canvas.drawRect(x + width - thickness, y, thickness, height, color,
                  UI_DEPTH);
}

} // namespace

NameEntryPanel::NameEntryPanel() {
  this->wiggler.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);
}

void NameEntryPanel::open(std::string initialName, AcceptHandler onAccept,
                          CancelHandler onCancel) {
  this->opened = true;
  this->name = std::move(initialName);
  this->letterRow = 0;
  this->letterColumn = 0;
  this->optionIndex = 0;
  this->selectingOptions = false;
  this->time = 0.0f;
  this->openEase = 0.0f;
  this->wiggler.start();
  this->acceptHandler = std::move(onAccept);
  this->cancelHandler = std::move(onCancel);
}

void NameEntryPanel::handleUp() {
  if (!this->opened)
    return;

  if (this->selectingOptions) {
    this->selectingOptions = false;
    this->letterRow = LETTER_ROWS - 1;
    this->wiggler.start();
    return;
  }

  if (this->letterRow > 0) {
    this->letterRow--;
    this->wiggler.start();
  }
}

void NameEntryPanel::handleDown() {
  if (!this->opened || this->selectingOptions)
    return;

  if (this->letterRow < LETTER_ROWS - 1) {
    this->letterRow++;
    this->wiggler.start();
    return;
  }

  this->selectingOptions = true;
  this->wiggler.start();
}

void NameEntryPanel::handleLeft() {
  if (!this->opened)
    return;

  if (this->selectingOptions) {
    if (this->optionIndex <= 0)
      return;
    this->optionIndex--;
  } else {
    this->letterColumn =
        (this->letterColumn + LETTER_COLUMNS - 1) % LETTER_COLUMNS;
  }
  this->wiggler.start();
}

void NameEntryPanel::handleRight() {
  if (!this->opened)
    return;

  if (this->selectingOptions) {
    if (this->optionIndex >= OPTION_COUNT - 1)
      return;
    this->optionIndex++;
  } else {
    this->letterColumn = (this->letterColumn + 1) % LETTER_COLUMNS;
  }
  this->wiggler.start();
}

void NameEntryPanel::handleConfirm() {
  if (!this->opened)
    return;

  if (!this->selectingOptions) {
    const char letter = LETTERS[this->letterRow][this->letterColumn];
    this->append(letter);
    return;
  }

  switch (this->optionIndex) {
  case 0:
    this->cancel();
    return;
  case 1:
    if (this->name.empty())
      return;
    this->append(' ');
    return;
  case 2:
    this->backspace();
    return;
  case 3:
    this->accept();
    return;
  }
}

void NameEntryPanel::handleCancel() {
  if (!this->opened)
    return;

  if (!this->name.empty()) {
    this->backspace();
    return;
  }

  this->cancel();
}

void NameEntryPanel::update(float dt) {
  if (!this->opened)
    return;

  this->time += dt;
  this->openEase = std::min(1.0f, this->openEase + dt * OPEN_SPEED);
  this->wiggler.update(dt);
}

bool NameEntryPanel::isOptionEnabled(int index) const {
  switch (index) {
  case 0:
    return true;
  case 1:
    return !this->name.empty() &&
           this->name.size() < static_cast<std::size_t>(NAME_MAX_LENGTH);
  case 2:
  case 3:
    return !this->name.empty();
  default:
    return false;
  }
}

void NameEntryPanel::append(char ch) {
  if (this->name.size() >= static_cast<std::size_t>(NAME_MAX_LENGTH))
    return;

  this->name.push_back(ch);
  this->wiggler.start();
}

void NameEntryPanel::backspace() {
  if (this->name.empty())
    return;

  this->name.pop_back();
  this->wiggler.start();
}

void NameEntryPanel::accept() {
  if (this->name.empty())
    return;

  const std::string result = this->name;
  AcceptHandler handler = std::move(this->acceptHandler);
  this->close();
  if (handler != nullptr)
    handler(result);
}

void NameEntryPanel::cancel() {
  CancelHandler handler = std::move(this->cancelHandler);
  this->close();
  if (handler != nullptr)
    handler();
}

void NameEntryPanel::close() {
  this->opened = false;
  this->acceptHandler = nullptr;
  this->cancelHandler = nullptr;
}

void NameEntryPanel::draw(Canvas2D &canvas, const BitmapFont &font,
                          const BitmapFont &buttonFont) const {
  if (!this->opened)
    return;

  const float ease = Easing::cubicOut(this->openEase);
  const Color selectedColor =
      getSelectionColor(this->time).withAlpha(ease);
  const Color textColor = Color::WHITE.withAlpha(0.85f * ease);
  const Color disabledColor = DISABLED_COLOR.withAlpha(0.8f * ease);
  const float wiggle = this->wiggler.getValue() * WIGGLE_DISTANCE;
  const float scale = 0.9f + 0.1f * ease;

  canvas.drawRect(-10.0f, -10.0f, SCREEN_WIDTH + 20.0f,
                  SCREEN_HEIGHT + 20.0f, DIM_COLOR.withAlpha(0.8f * ease),
                  UI_DEPTH);

  canvas.push(SCREEN_WIDTH * 0.5f, SCREEN_HEIGHT * 0.5f, scale, scale);
  canvas.push(-SCREEN_WIDTH * 0.5f, -SCREEN_HEIGHT * 0.5f);

  canvas.drawRect(PANEL_LEFT, PANEL_TOP, PANEL_WIDTH, PANEL_HEIGHT,
                  PANEL_COLOR.withAlpha(0.96f * ease), UI_DEPTH);
  drawOutline(canvas, PANEL_LEFT, PANEL_TOP, PANEL_WIDTH, PANEL_HEIGHT,
              PANEL_BORDER, Color::WHITE.withAlpha(0.3f * ease));

  drawTextLeftCentered(canvas, font, "名字", NAME_LABEL_X, NAME_CENTER_Y,
                       NAME_LABEL_SCALE, Color::WHITE.withAlpha(0.55f * ease));
  drawTextLeftCentered(canvas, font, this->name, NAME_TEXT_X, NAME_CENTER_Y,
                       NAME_SCALE, textColor);

  const float caretX =
      NAME_TEXT_X + canvas.measureString(font, this->name) * NAME_SCALE;
  if (std::fmod(this->time, CARET_INTERVAL) < CARET_VISIBLE_TIME) {
    canvas.drawRect(caretX, NAME_CENTER_Y - CARET_HEIGHT * 0.5f, CARET_WIDTH,
                    CARET_HEIGHT, Color::WHITE.withAlpha(0.9f * ease),
                    UI_DEPTH);
  }

  canvas.drawRect(NAME_TEXT_X, NAME_UNDERLINE_Y,
                  NAME_UNDERLINE_RIGHT - NAME_TEXT_X,
                  NAME_UNDERLINE_THICKNESS,
                  Color::WHITE.withAlpha(0.3f * ease), UI_DEPTH);

  for (int row = 0; row < LETTER_ROWS; row++) {
    for (int column = 0; column < LETTER_COLUMNS; column++) {
      const bool selected =
          !this->selectingOptions && this->letterRow == row &&
          this->letterColumn == column;
      const float centerX =
          GRID_CENTER_X + (column - (LETTER_COLUMNS - 1) * 0.5f) *
                              GRID_COLUMN_SPACING;
      const float centerY = GRID_ROW_Y[row] + (selected ? wiggle : 0.0f);
      const char letter[2] = {LETTERS[row][column], '\0'};
      if (selected)
        drawTextCentered(canvas, buttonFont, letter, centerX, centerY,
                         GRID_SELECTED_SCALE, selectedColor);
      else
        drawTextCentered(canvas, font, letter, centerX, centerY, GRID_SCALE,
                         textColor);
    }
  }

  for (int i = 0; i < OPTION_COUNT; i++) {
    const bool selected = this->selectingOptions && this->optionIndex == i;
    const bool enabled = this->isOptionEnabled(i);
    Color color = textColor;
    if (!enabled)
      color = disabledColor;
    else if (selected)
      color = selectedColor;
    drawTextCentered(canvas, buttonFont, OPTION_LABELS[i], OPTION_CENTER_X[i],
                     OPTION_CENTER_Y + (selected ? wiggle : 0.0f), OPTION_SCALE,
                     color);
  }

  drawTextCentered(canvas, font, "方向键移动，确认，取消", GRID_CENTER_X,
                   HINT_CENTER_Y, HINT_SCALE,
                   Color::WHITE.withAlpha(0.4f * ease));

  canvas.pop();
  canvas.pop();
}

} // namespace celeste::game
