#include "game/scene/overworld/file_select/assist_mode_panel.h"

#include "engine/core/easing.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "game/ui/ui_draw.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::render;

namespace {

constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr float CENTER_X = SCREEN_WIDTH * 0.5f;

constexpr float TITLE_Y = 230.0f;
constexpr float TITLE_SCALE = 1.3f;
constexpr float PAGE_Y = 520.0f;
constexpr float PAGE_SCALE = 0.85f;
constexpr float QUESTION_Y = 500.0f;
constexpr float QUESTION_SCALE = 0.9f;
constexpr float YES_Y = 630.0f;
constexpr float NO_Y = 720.0f;
constexpr float ANSWER_SCALE = 0.8f;
constexpr float HINT_Y = 990.0f;
constexpr float HINT_SCALE = 0.5f;
constexpr float DOTS_Y = 930.0f;
constexpr float DOT_SIZE = 12.0f;
constexpr float DOT_SPACING = 34.0f;
constexpr float WIGGLE_DISTANCE = 8.0f;
constexpr float WIGGLE_DURATION = 0.4f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float FADE_SPEED = 4.0f;
constexpr float CONTENT_SPEED = 8.0f;
constexpr float SELECTION_FLASH_INTERVAL = 0.1f;

const Color DIM_COLOR = Color::fromHex(0x000000);
const Color TITLE_COLOR = Color::fromHex(0x44ADF7);
const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);

Color getSelectionColor(float time) {
  const float phase = std::fmod(time, SELECTION_FLASH_INTERVAL * 2.0f);
  return phase >= SELECTION_FLASH_INTERVAL ? SELECTED_COLOR_B
                                           : SELECTED_COLOR_A;
}

} // namespace

AssistModePanel::AssistModePanel() {
  this->wiggler.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);
}

void AssistModePanel::open(bool currentlyEnabled, FinishHandler onFinish) {
  this->opened = true;
  this->pages.clear();
  if (!currentlyEnabled) {
    this->pages.emplace_back("辅助模式可以降低游戏难度。");
    this->pages.emplace_back("当前仅记录辅助模式开关。");
  }
  this->pageIndex = 0;
  this->questionIndex = 1;
  this->fade = 0.0f;
  this->contentEase = 1.0f;
  this->time = 0.0f;
  this->finishHandler = std::move(onFinish);
  this->wiggler.start();
}

bool AssistModePanel::isQuestionPage() const {
  return this->pageIndex >= static_cast<int>(this->pages.size());
}

void AssistModePanel::showPage(int index) {
  this->pageIndex = index;
  this->contentEase = 0.0f;
  this->wiggler.start();
}

void AssistModePanel::handleLeft() {
  if (!this->opened || this->pageIndex <= 0)
    return;

  this->showPage(this->pageIndex - 1);
}

void AssistModePanel::handleRight() {
  if (!this->opened || this->pageIndex >= static_cast<int>(this->pages.size()))
    return;

  this->showPage(this->pageIndex + 1);
}

void AssistModePanel::handleUp() {
  if (!this->opened || !this->isQuestionPage() || this->questionIndex <= 0)
    return;

  this->questionIndex--;
  this->wiggler.start();
}

void AssistModePanel::handleDown() {
  if (!this->opened || !this->isQuestionPage() || this->questionIndex >= 1)
    return;

  this->questionIndex++;
  this->wiggler.start();
}

void AssistModePanel::handleConfirm() {
  if (!this->opened)
    return;

  if (!this->isQuestionPage()) {
    this->showPage(this->pageIndex + 1);
    return;
  }

  this->finish(this->questionIndex == 0);
}

void AssistModePanel::handleCancel() {
  if (!this->opened)
    return;

  this->finish(std::nullopt);
}

void AssistModePanel::finish(std::optional<bool> enabled) {
  FinishHandler handler = std::move(this->finishHandler);
  this->opened = false;
  this->finishHandler = nullptr;
  if (handler != nullptr)
    handler(enabled);
}

void AssistModePanel::update(float dt) {
  if (!this->opened)
    return;

  this->time += dt;
  this->fade = std::min(1.0f, this->fade + dt * FADE_SPEED);
  this->contentEase =
      std::min(1.0f, this->contentEase + dt * CONTENT_SPEED);
  this->wiggler.update(dt);
}

void AssistModePanel::draw(Canvas2D &canvas, const BitmapFont &font,
                           const BitmapFont &buttonFont) const {
  if (!this->opened)
    return;

  const float ease = this->fade;
  const float content = Easing::cubicOut(this->contentEase);
  const float alpha = ease * content;
  const float wiggle = this->wiggler.getValue() * WIGGLE_DISTANCE;

  canvas.drawRect(-10.0f, -10.0f, SCREEN_WIDTH + 20.0f,
                  SCREEN_HEIGHT + 20.0f, DIM_COLOR.withAlpha(0.9f * ease),
                  UI_DEPTH);

  drawTextCentered(canvas, buttonFont, "辅助模式", CENTER_X, TITLE_Y,
                   TITLE_SCALE, TITLE_COLOR.withAlpha(ease));

  if (!this->isQuestionPage()) {
    drawTextCentered(canvas, font, this->pages[this->pageIndex], CENTER_X,
                     PAGE_Y, PAGE_SCALE, Color::WHITE.withAlpha(0.9f * alpha));
  } else {
    drawTextCentered(canvas, font, "要打开辅助模式吗？", CENTER_X, QUESTION_Y,
                     QUESTION_SCALE, Color::WHITE.withAlpha(0.95f * alpha));

    const Color selectedColor = getSelectionColor(this->time).withAlpha(alpha);
    const Color normalColor = Color::WHITE.withAlpha(0.9f * alpha);
    const bool yesSelected = this->questionIndex == 0;
    const bool noSelected = this->questionIndex == 1;

    drawTextCentered(canvas, buttonFont, "是",
                     CENTER_X + (yesSelected ? wiggle : 0.0f), YES_Y,
                     ANSWER_SCALE,
                     yesSelected ? selectedColor : normalColor);
    drawTextCentered(canvas, buttonFont, "否",
                     CENTER_X + (noSelected ? wiggle : 0.0f), NO_Y,
                     ANSWER_SCALE,
                     noSelected ? selectedColor : normalColor);
  }

  if (!this->pages.empty()) {
    const int pageCount = static_cast<int>(this->pages.size()) + 1;
    const float totalWidth =
        static_cast<float>(pageCount - 1) * DOT_SPACING + DOT_SIZE;
    const float startX = CENTER_X - totalWidth * 0.5f;
    for (int i = 0; i < pageCount; i++) {
      const bool active = i == this->pageIndex;
      const Color color =
          active ? TITLE_COLOR.withAlpha(0.9f * ease)
                 : Color::WHITE.withAlpha(0.25f * ease);
      canvas.drawRect(
          startX + static_cast<float>(i) * DOT_SPACING - DOT_SIZE * 0.5f,
          DOTS_Y - DOT_SIZE * 0.5f, DOT_SIZE, DOT_SIZE, color, UI_DEPTH);
    }
  }

  const char *hint =
      this->isQuestionPage() ? "方向键移动，确认，取消" : "确认继续，取消";
  drawTextCentered(canvas, font, hint, CENTER_X, HINT_Y, HINT_SCALE,
                   Color::WHITE.withAlpha(0.45f * ease));
}

} // namespace celeste::game
