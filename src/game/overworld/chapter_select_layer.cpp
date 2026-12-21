#include "game/overworld/chapter_select_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/easing.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "engine/scene/scene_layer_context.h"
#include "game/asset/texture_atlas.h"
#include "game/overworld/chapter_catalog.h"
#include "game/scene/ui_draw.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr float CENTER_X = 960.0f;
constexpr float ICON_SPACING = 132.0f;
constexpr float ICON_OFFSET = 80.0f;
constexpr float ICON_IDLE_Y = 130.0f;
constexpr float ICON_SELECTED_Y = 140.0f;
constexpr float ICON_HIDDEN_Y = -100.0f;
constexpr float ICON_IDLE_SIZE = 100.0f;
constexpr float ICON_SELECTED_SIZE = 144.0f;
constexpr float ICON_MOVE_SPEED = 2400.0f;
constexpr float ICON_SIZE_EASE_SPEED = 4.0f;

constexpr float PANEL_OPEN_X = 1070.0f;
constexpr float PANEL_CLOSE_X = 2220.0f;
constexpr float PANEL_Y = 100.0f;
constexpr float PANEL_ICON_OFFSET_X = 690.0f;
constexpr float PANEL_ICON_OFFSET_Y = 86.0f;
constexpr float PANEL_CONTENT_X = 440.0f;
constexpr float PANEL_CARD_TOP_OFFSET_Y = -32.0f;
constexpr float PANEL_BASE_HEIGHT = 300.0f;
constexpr float PANEL_EXPANDED_HEIGHT = 540.0f;
constexpr float PANEL_TITLE_OFFSET_X = -60.0f;
constexpr float PANEL_EASE_SPEED = 4.0f;

constexpr float INPUT_DELAY = 0.15f;
constexpr float LOCKED_SHAKE_DURATION = 0.35f;

constexpr int ICON_DEPTH = 2;
constexpr int SELECTED_ICON_DEPTH = 3;
constexpr int LOCK_DEPTH = 4;
constexpr int PANEL_DEPTH = 1;

constexpr const char *ATLAS_PATH = "atlases/Gui0/index.json";
constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *HINT_FONT_PATH = "fonts/chinese_outline.json";

// 原版 world_map 专用音效尚未导出，先复用现有 UI 音效
constexpr const char *ROLL_LEFT_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_RIGHT_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *SELECT_SOUND_PATH = "audio/sfx/ui/button_select.ogg";
constexpr const char *START_SOUND_PATH = "audio/sfx/ui/button_climb.ogg";
constexpr const char *BACK_SOUND_PATH = "audio/sfx/ui/button_back.ogg";

const Color TAB_COLOR = Color::fromHex(0x3c6180);
const Color BLACK_TEXT = Color::fromHex(0x000000);

float approach(float value, float target, float maxDelta) {
  if (value < target)
    return std::min(target, value + maxDelta);
  if (value > target)
    return std::max(target, value - maxDelta);
  return target;
}

std::string formatPlayTime(double seconds) {
  const long long total = std::max(0LL, static_cast<long long>(seconds));
  const long long minutes = total / 60;
  const long long secs = total % 60;
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%lld:%02lld", minutes, secs);
  return buffer;
}

void drawCentered(Canvas2D &canvas, const Subtexture &subtexture, float centerX,
                  float centerY, float scale, const Color &color, int depth) {
  const float width = subtexture.getSourceWidth() * scale;
  const float height = subtexture.getSourceHeight() * scale;
  canvas.push(centerX - width * 0.5f, centerY - height * 0.5f, scale, scale);
  canvas.draw(subtexture, 0.0f, 0.0f, color, depth);
  canvas.pop();
}

void drawTextRightCenteredDepth(Canvas2D &canvas, const BitmapFont &font,
                                const std::string &text, float rightX,
                                float centerY, float scale, const Color &color,
                                int depth) {
  const float width = canvas.measureString(font, text) * scale;
  canvas.push(rightX - width, centerY - font.getLineHeight() * scale * 0.5f,
              scale, scale);
  canvas.drawString(font, text, 0.0f, 0.0f, color, depth);
  canvas.pop();
}

void drawTextCenteredDepth(Canvas2D &canvas, const BitmapFont &font,
                           const std::string &text, float centerX,
                           float centerY, float scale, const Color &color,
                           int depth) {
  const float width = canvas.measureString(font, text) * scale;
  canvas.push(centerX - width * 0.5f,
              centerY - font.getLineHeight() * scale * 0.5f, scale, scale);
  canvas.drawString(font, text, 0.0f, 0.0f, color, depth);
  canvas.pop();
}

} // namespace

ChapterSelectLayer::ChapterSelectLayer(const std::vector<ChapterData> &chapters,
                                       ChapterSelectCallbacks callbacks,
                                       int initialIndex)
    : chapters(chapters), callbacks(std::move(callbacks)) {
  if (this->chapters.empty())
    this->selectedIndex = 0;
  else
    this->selectedIndex =
        std::clamp(initialIndex, 0, static_cast<int>(this->chapters.size()) - 1);
}

float ChapterSelectLayer::idleX(int index) const {
  float x = CENTER_X + static_cast<float>(index - this->selectedIndex) * ICON_SPACING;
  if (index < this->selectedIndex)
    x -= ICON_OFFSET;
  else if (index > this->selectedIndex)
    x += ICON_OFFSET;
  return x;
}

float ChapterSelectLayer::idleY(int index) const {
  return index == this->selectedIndex ? ICON_SELECTED_Y : ICON_IDLE_Y;
}

float ChapterSelectLayer::panelX() const {
  return PANEL_CLOSE_X + (PANEL_OPEN_X - PANEL_CLOSE_X) *
                             Easing::cubicOut(this->panelEase);
}

float ChapterSelectLayer::panelHeight(const ChapterPanelStats &stats) const {
  const ChapterData *chapter = this->selectedChapter();
  if (chapter == nullptr || chapter->interlude)
    return PANEL_BASE_HEIGHT;
  return stats.completed ? PANEL_EXPANDED_HEIGHT : PANEL_BASE_HEIGHT;
}

float ChapterSelectLayer::shakeOffset() const {
  if (this->shakeTime <= 0.0f)
    return 0.0f;

  const float percent = this->shakeTime / LOCKED_SHAKE_DURATION;
  return std::sin(percent * 40.0f) * 8.0f * percent;
}

const ChapterData *ChapterSelectLayer::selectedChapter() const {
  if (this->selectedIndex < 0 ||
      static_cast<std::size_t>(this->selectedIndex) >= this->chapters.size())
    return nullptr;
  return &this->chapters[static_cast<std::size_t>(this->selectedIndex)];
}

bool ChapterSelectLayer::onLoad(SceneLayerContext &context) {
  this->atlas = context.getAssets().load<TextureAtlas>(ATLAS_PATH);
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);
  this->hintFont = context.getAssets().load<BitmapFont>(HINT_FONT_PATH);
  if (this->atlas == nullptr || this->font == nullptr ||
      this->hintFont == nullptr)
    return false;

  this->unlocked.resize(this->chapters.size(), false);
  for (std::size_t i = 0; i < this->chapters.size(); i++) {
    if (this->callbacks.isUnlocked != nullptr)
      this->unlocked[i] = this->callbacks.isUnlocked(this->chapters[i].id);
  }

  this->icons.resize(this->chapters.size());
  for (std::size_t i = 0; i < this->icons.size(); i++) {
    this->icons[i].x = this->idleX(static_cast<int>(i));
    this->icons[i].y = ICON_HIDDEN_Y;
    this->icons[i].sizeEase = static_cast<int>(i) == this->selectedIndex ? 1.0f : 0.0f;
  }

  Action left;
  left.set(ActionType::PRESS, [this] { this->handleLeft(); });
  Action right;
  right.set(ActionType::PRESS, [this] { this->handleRight(); });
  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->handleConfirm(); });
  Action cancel;
  cancel.set(ActionType::PRESS, [this] { this->handleCancel(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_LEFT, left);
  mapping.bind(KeyCode::KEY_RIGHT, right);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ESCAPE, cancel);
  mapping.bind(KeyCode::KEY_X, cancel);
  return true;
}

void ChapterSelectLayer::onEnter() {
  this->leaving = false;
  this->showingPanel = false;
  this->panelEase = 0.0f;
  this->inputDelay = 0.2f;
  this->shakeTime = 0.0f;

  for (std::size_t i = 0; i < this->icons.size(); i++) {
    this->icons[i].x = this->idleX(static_cast<int>(i));
    this->icons[i].y = ICON_HIDDEN_Y;
    this->icons[i].sizeEase =
        static_cast<int>(i) == this->selectedIndex ? 1.0f : 0.0f;
  }
}

void ChapterSelectLayer::changeSelection(int index) {
  if (index < 0 || static_cast<std::size_t>(index) >= this->chapters.size())
    return;
  if (index == this->selectedIndex)
    return;

  this->selectedIndex = index;
  this->inputDelay = INPUT_DELAY;
  if (this->callbacks.areaSelected != nullptr)
    this->callbacks.areaSelected(index);
}

void ChapterSelectLayer::handleLeft() {
  if (this->leaving || this->showingPanel || this->panelEase > 0.05f ||
      this->inputDelay > 0.0f)
    return;
  if (this->selectedIndex <= 0)
    return;

  if (this->callbacks.playSound != nullptr)
    this->callbacks.playSound(ROLL_LEFT_SOUND_PATH);
  this->changeSelection(this->selectedIndex - 1);
}

void ChapterSelectLayer::handleRight() {
  if (this->leaving || this->showingPanel || this->panelEase > 0.05f ||
      this->inputDelay > 0.0f)
    return;
  if (this->selectedIndex + 1 >= static_cast<int>(this->chapters.size()))
    return;

  if (this->callbacks.playSound != nullptr)
    this->callbacks.playSound(ROLL_RIGHT_SOUND_PATH);
  this->changeSelection(this->selectedIndex + 1);
}

void ChapterSelectLayer::openPanel() {
  if (this->showingPanel)
    return;

  this->showingPanel = true;
  this->inputDelay = INPUT_DELAY;
  if (this->callbacks.playSound != nullptr)
    this->callbacks.playSound(SELECT_SOUND_PATH);
  if (this->callbacks.panelOpened != nullptr)
    this->callbacks.panelOpened(this->selectedIndex);
}

void ChapterSelectLayer::handleConfirm() {
  if (this->leaving)
    return;

  if (this->showingPanel) {
    if (this->panelEase < 0.5f || this->callbacks.enterChapter == nullptr)
      return;
    if (!this->callbacks.enterChapter(this->selectedIndex)) {
      this->shakeTime = LOCKED_SHAKE_DURATION;
      return;
    }
    this->leaving = true;
    if (this->callbacks.playSound != nullptr)
      this->callbacks.playSound(START_SOUND_PATH);
    return;
  }

  if (this->panelEase > 0.05f || this->inputDelay > 0.0f)
    return;
  if (!this->unlocked[static_cast<std::size_t>(this->selectedIndex)]) {
    this->shakeTime = LOCKED_SHAKE_DURATION;
    if (this->callbacks.playSound != nullptr)
      this->callbacks.playSound(BACK_SOUND_PATH);
    return;
  }

  this->openPanel();
}

void ChapterSelectLayer::handleCancel() {
  if (this->leaving)
    return;

  if (this->showingPanel) {
    if (this->panelEase < 0.5f)
      return;
    this->showingPanel = false;
    this->inputDelay = INPUT_DELAY;
    if (this->callbacks.playSound != nullptr)
      this->callbacks.playSound(BACK_SOUND_PATH);
    if (this->callbacks.panelClosed != nullptr)
      this->callbacks.panelClosed(this->selectedIndex);
    return;
  }

  if (this->panelEase > 0.05f || this->inputDelay > 0.0f)
    return;
  if (this->callbacks.backToTitle == nullptr)
    return;
  if (this->callbacks.backToTitle()) {
    this->leaving = true;
    if (this->callbacks.playSound != nullptr)
      this->callbacks.playSound(BACK_SOUND_PATH);
  }
}

void ChapterSelectLayer::update(double dt) {
  const float delta = static_cast<float>(dt);
  this->inputDelay = std::max(0.0f, this->inputDelay - delta);
  this->shakeTime = std::max(0.0f, this->shakeTime - delta);
  this->panelEase = approach(this->panelEase,
                             this->showingPanel ? 1.0f : 0.0f,
                             delta * PANEL_EASE_SPEED);

  for (std::size_t i = 0; i < this->icons.size(); i++) {
    IconVisual &icon = this->icons[i];
    float targetX = this->idleX(static_cast<int>(i));
    float targetY = this->idleY(static_cast<int>(i));
    if (this->showingPanel) {
      if (static_cast<int>(i) == this->selectedIndex) {
        targetX = PANEL_OPEN_X + PANEL_ICON_OFFSET_X;
        targetY = PANEL_Y + PANEL_ICON_OFFSET_Y;
      } else {
        targetY = ICON_HIDDEN_Y;
      }
    }

    icon.x = approach(icon.x, targetX, delta * ICON_MOVE_SPEED);
    icon.y = approach(icon.y, targetY, delta * ICON_MOVE_SPEED);
    icon.sizeEase = approach(
        icon.sizeEase, static_cast<int>(i) == this->selectedIndex ? 1.0f : 0.0f,
        delta * ICON_SIZE_EASE_SPEED);
  }
}

void ChapterSelectLayer::drawIcon(Canvas2D &canvas, int index, int depth) const {
  if (this->atlas == nullptr || index < 0 ||
      static_cast<std::size_t>(index) >= this->chapters.size() ||
      static_cast<std::size_t>(index) >= this->icons.size())
    return;

  const ChapterData &chapter = this->chapters[static_cast<std::size_t>(index)];
  const IconVisual &icon = this->icons[static_cast<std::size_t>(index)];
  const Subtexture *front = this->atlas->get(chapter.icon);
  if (front == nullptr)
    return;

  const bool unlocked = this->unlocked[static_cast<std::size_t>(index)];
  const float size = ICON_IDLE_SIZE +
                     (ICON_SELECTED_SIZE - ICON_IDLE_SIZE) *
                         Easing::cubicInOut(icon.sizeEase);
  const float scale = size / front->getWidth();
  const float x = icon.x + (index == this->selectedIndex
                                ? this->shakeOffset()
                                : 0.0f);
  const Color color = unlocked ? Color::WHITE : Color::WHITE.withAlpha(0.35f);
  drawCentered(canvas, *front, x, icon.y, scale, color, depth);

  if (unlocked)
    return;

  const Subtexture *lock = this->atlas->get("areas/lock");
  if (lock == nullptr)
    return;

  drawCentered(canvas, *lock, x, icon.y, 60.0f / lock->getWidth(),
               Color::WHITE.withAlpha(0.85f), depth + 1);
}

void ChapterSelectLayer::drawPanel(Canvas2D &canvas) const {
  const ChapterData *chapter = this->selectedChapter();
  if (chapter == nullptr || this->atlas == nullptr)
    return;

  ChapterPanelStats stats;
  if (this->callbacks.getStats != nullptr)
    stats = this->callbacks.getStats(this->selectedIndex);

  const float x = this->panelX();
  const float y = PANEL_Y;
  const float height = this->panelHeight(stats);

  const Subtexture *cardTop = this->atlas->get("areaselect/cardtop");
  const Subtexture *card = this->atlas->get("areaselect/card");
  const Subtexture *title = this->atlas->get("areaselect/title");
  const Subtexture *accent = this->atlas->get("areaselect/accent");
  const Subtexture *tab = this->atlas->get("areaselect/tab");
  const Subtexture *play = this->atlas->get("menu/play");

  if (cardTop != nullptr)
    canvas.draw(*cardTop, x, y + PANEL_CARD_TOP_OFFSET_Y, Color::WHITE,
                PANEL_DEPTH);
  if (card != nullptr && cardTop != nullptr) {
    const float cardHeight = height;
    Subtexture cropped(card->getTexture(), card->getSourceWidth(),
                       card->getSourceHeight(), card->getWidth(), cardHeight,
                       card->getX(), card->getY() + card->getHeight() - cardHeight);
    cropped.setOffsetX(card->getOffsetX());
    cropped.setOffsetY(card->getOffsetY());
    canvas.draw(cropped, x, y + PANEL_CARD_TOP_OFFSET_Y + cardTop->getHeight(),
                Color::WHITE, PANEL_DEPTH);
  }

  if (title != nullptr)
    canvas.draw(*title, x + PANEL_TITLE_OFFSET_X, y, chapter->titleBaseColor,
                PANEL_DEPTH + 1);
  if (accent != nullptr)
    canvas.draw(*accent, x + PANEL_TITLE_OFFSET_X, y, chapter->titleAccentColor,
                PANEL_DEPTH + 1);

  const float titleRightX = x + PANEL_ICON_OFFSET_X - 100.0f;
  const Color titleTextColor = chapter->titleTextColor.withAlpha(0.8f);
  if (chapter->interlude) {
    drawTextRightCenteredDepth(canvas, *this->font, chapter->name, titleRightX,
                               y + PANEL_ICON_OFFSET_Y, 0.75f, titleTextColor,
                               PANEL_DEPTH + 2);
  } else {
    drawTextRightCenteredDepth(canvas, *this->font, chapter->name, titleRightX,
                               y + 62.0f, 0.75f, titleTextColor,
                               PANEL_DEPTH + 2);

    char chapterBuffer[32];
    std::snprintf(chapterBuffer, sizeof(chapterBuffer), "第 %02d 章",
                  chapter->id);
    drawTextRightCenteredDepth(canvas, *this->font, chapterBuffer, titleRightX,
                               y + 106.0f, 0.45f,
                               chapter->titleAccentColor.withAlpha(0.8f),
                               PANEL_DEPTH + 2);
  }

  const float statsX = x + PANEL_CONTENT_X;
  const float statsY = y + 290.0f;
  if (height > PANEL_BASE_HEIGHT) {
    const Subtexture *skull = this->atlas->get("collectables/skullBlue");
    if (skull != nullptr)
      drawCentered(canvas, *skull, statsX - 140.0f, statsY, 0.8f, Color::WHITE,
                   PANEL_DEPTH + 2);

    drawTextRightCenteredDepth(canvas, *this->font,
                               std::to_string(stats.deaths), statsX + 20.0f,
                               statsY, 0.65f, Color::WHITE, PANEL_DEPTH + 2);
    drawTextRightCenteredDepth(canvas, *this->font,
                               "时间 " + formatPlayTime(stats.playTimeSeconds),
                               statsX + 190.0f, statsY, 0.5f,
                               Color::WHITE.withAlpha(0.85f), PANEL_DEPTH + 2);
    drawTextRightCenteredDepth(canvas, *this->font, "已通关", statsX + 190.0f,
                               statsY + 60.0f, 0.5f,
                               chapter->titleAccentColor.withAlpha(0.9f),
                               PANEL_DEPTH + 2);
  }

  const std::string optionLabel = chapter->interlude ? "开始" : "攀登";
  drawTextCenteredDepth(canvas, *this->font, optionLabel,
                        x + PANEL_CONTENT_X, y + height - 12.0f, 0.5f,
                        BLACK_TEXT.withAlpha(0.8f), PANEL_DEPTH + 2);

  const float optionX = x + PANEL_CONTENT_X;
  const float optionY = y + 128.0f + height;
  if (tab != nullptr)
    drawCentered(canvas, *tab, optionX, optionY + 10.0f, 1.0f, TAB_COLOR,
                 PANEL_DEPTH + 1);
  if (play != nullptr && tab != nullptr) {
    const float scale = (tab->getWidth() - 50.0f) / play->getWidth();
    drawCentered(canvas, *play, optionX, optionY, scale, Color::WHITE,
                 PANEL_DEPTH + 2);
  }
}

void ChapterSelectLayer::drawHints(Canvas2D &canvas) const {
  if (this->hintFont == nullptr)
    return;

  const std::string hint = this->showingPanel
                               ? "C 确定    X 返回"
                               : "← → 选择    C 确定    X 返回";
  drawTextRightCenteredDepth(canvas, *this->hintFont, hint, 1880.0f, 1024.0f,
                             0.45f, Color::WHITE.withAlpha(0.85f), 10);
}

void ChapterSelectLayer::draw(Canvas2D &canvas) const {
  if (this->atlas == nullptr)
    return;

  if (this->panelEase > 0.0f)
    this->drawPanel(canvas);

  for (std::size_t i = 0; i < this->icons.size(); i++) {
    const int depth = static_cast<int>(i) == this->selectedIndex
                          ? SELECTED_ICON_DEPTH
                          : ICON_DEPTH;
    this->drawIcon(canvas, static_cast<int>(i), depth);
  }
  this->drawHints(canvas);
}

} // namespace celeste::game
