#include "game/scene/overworld/chapter_select/chapter_select_layer.h"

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
#include "game/map/chapter_catalog.h"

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
constexpr float ICON_ENTER_DURATION = 0.25f;
constexpr float ICON_ENTER_STAGGER = 0.01f;
constexpr float ICON_EXIT_DURATION = 0.25f;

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
constexpr float FLIP_DURATION = 0.6f;
constexpr float SCARF_EASE_SPEED = 3.0f;
constexpr float SCARF_SEGMENT_HEIGHT = 2.0f;
constexpr float NEW_WIGGLE_INTERVAL = 1.5f;
constexpr float NEW_WIGGLE_DURATION = 0.8f;
constexpr float NEW_WIGGLE_HEIGHT = 30.0f;
constexpr float MARKER_DRAW_HEIGHT = 160.0f;
constexpr float MARKER_FRAME_SPEED = 8.0f;
constexpr int MARKER_FRAME_WIDTH = 223;
constexpr int MARKER_FRAME_HEIGHT = 284;
constexpr int MARKER_FRAME_COUNT = 10;

// Canvas2D 按 depth 从大到小绘制，depth 越小越靠前。
constexpr int HINT_DEPTH = 0;
constexpr int SELECTED_ICON_DEPTH = 10;
constexpr int ICON_DEPTH = 20;
constexpr int PANEL_DEPTH = 30;
constexpr int PANEL_TITLE_DEPTH = PANEL_DEPTH - 1;
constexpr int PANEL_CONTENT_DEPTH = PANEL_DEPTH - 2;
constexpr int SCARF_DEPTH = 50;
constexpr int MARKER_DEPTH = 100;

constexpr const char *ATLAS_PATH = "atlases/Gui0/index.json";
constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *HINT_FONT_PATH = "fonts/chinese_outline.json";
constexpr const char *MARKER_BACKPACK_PATH =
    "textures/overworld/marker_run_backpack.png";
constexpr const char *MARKER_NO_BACKPACK_PATH =
    "textures/overworld/marker_run_no_backpack.png";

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
    this->selectedIndex = std::clamp(
        initialIndex, 0, static_cast<int>(this->chapters.size()) - 1);
}

float ChapterSelectLayer::idleX(int index) const {
  float x =
      CENTER_X + static_cast<float>(index - this->selectedIndex) * ICON_SPACING;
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
  return PANEL_CLOSE_X +
         (PANEL_OPEN_X - PANEL_CLOSE_X) * Easing::cubicOut(this->panelEase);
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
  this->markerBackpackTexture =
      context.getAssets().load<Texture>(MARKER_BACKPACK_PATH);
  this->markerNoBackpackTexture =
      context.getAssets().load<Texture>(MARKER_NO_BACKPACK_PATH);
  if (this->atlas == nullptr || this->font == nullptr ||
      this->hintFont == nullptr)
    return false;
  if (this->markerBackpackTexture != nullptr)
    this->markerBackpackTexture->setLinear(true);
  if (this->markerNoBackpackTexture != nullptr)
    this->markerNoBackpackTexture->setLinear(true);

  this->unlocked.resize(this->chapters.size(), false);
  for (std::size_t i = 0; i < this->chapters.size(); i++) {
    if (this->callbacks.isUnlocked != nullptr)
      this->unlocked[i] = this->callbacks.isUnlocked(this->chapters[i].id);
  }
  if (!this->unlocked.empty() &&
      !this->unlocked[static_cast<std::size_t>(this->selectedIndex)]) {
    int fallback = this->findSelectable(this->selectedIndex, 1);
    if (fallback < 0)
      fallback = this->findSelectable(this->selectedIndex, -1);
    if (fallback >= 0)
      this->selectedIndex = fallback;
  }

  this->icons.resize(this->chapters.size());
  for (std::size_t i = 0; i < this->icons.size(); i++) {
    this->icons[i].x = this->idleX(static_cast<int>(i));
    this->icons[i].y = ICON_HIDDEN_Y;
    this->icons[i].sizeEase =
        static_cast<int>(i) == this->selectedIndex ? 1.0f : 0.0f;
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
  this->markerHidden = true;
  this->panelEase = 0.0f;
  this->flipEase = 0.0f;
  this->scarfEase = 0.0f;
  this->time = 0.0f;
  this->markerTime = 0.0f;
  this->newWiggleTimer = 0.0f;
  this->inputDelay = 0.2f;
  this->shakeTime = 0.0f;
  this->enterTime = 0.0f;
  this->leaveTime = 0.0f;
  this->exitIcons = false;
  this->exitNotified = false;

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
  this->markerHidden = true;
  this->inputDelay = INPUT_DELAY;
  if (this->callbacks.areaSelected != nullptr)
    this->callbacks.areaSelected(index);
}

int ChapterSelectLayer::findSelectable(int from, int step) const {
  for (int i = from + step;
       i >= 0 && i < static_cast<int>(this->chapters.size()); i += step) {
    if (static_cast<std::size_t>(i) < this->unlocked.size() &&
        this->unlocked[static_cast<std::size_t>(i)])
      return i;
  }
  return -1;
}

bool ChapterSelectLayer::isChapterNew(int index) const {
  if (index < 0 || static_cast<std::size_t>(index) >= this->unlocked.size() ||
      !this->unlocked[static_cast<std::size_t>(index)] ||
      index == this->selectedIndex || this->showingPanel || this->leaving)
    return false;

  int latestUnlocked = -1;
  for (std::size_t i = 0; i < this->unlocked.size(); i++) {
    if (this->unlocked[i])
      latestUnlocked = static_cast<int>(i);
  }
  if (index != latestUnlocked)
    return false;

  ChapterPanelStats stats;
  if (this->callbacks.getStats != nullptr)
    stats = this->callbacks.getStats(index);
  return stats.playTimeSeconds <= 0.0;
}

void ChapterSelectLayer::handleLeft() {
  if (this->leaving || this->showingPanel || this->panelEase > 0.05f ||
      this->inputDelay > 0.0f)
    return;
  const int next = this->findSelectable(this->selectedIndex, -1);
  if (next < 0)
    return;

  if (this->callbacks.playSound != nullptr)
    this->callbacks.playSound(ROLL_LEFT_SOUND_PATH);
  this->changeSelection(next);
}

void ChapterSelectLayer::handleRight() {
  if (this->leaving || this->showingPanel || this->panelEase > 0.05f ||
      this->inputDelay > 0.0f)
    return;
  const int next = this->findSelectable(this->selectedIndex, 1);
  if (next < 0)
    return;

  if (this->callbacks.playSound != nullptr)
    this->callbacks.playSound(ROLL_RIGHT_SOUND_PATH);
  this->changeSelection(next);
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
    this->startLeaving(false);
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
    this->startLeaving(true);
    if (this->callbacks.playSound != nullptr)
      this->callbacks.playSound(BACK_SOUND_PATH);
  }
}

void ChapterSelectLayer::startLeaving(bool hideIcons) {
  if (this->leaving)
    return;

  this->leaving = true;
  this->leaveTime = 0.0f;
  this->exitIcons = hideIcons;
  this->exitNotified = false;
  if (!hideIcons)
    return;

  for (IconVisual &icon : this->icons)
    icon.leaveFromY = icon.y;
}

void ChapterSelectLayer::update(double dt) {
  const float delta = static_cast<float>(dt);
  this->time += delta;
  this->markerTime += delta;
  this->enterTime += delta;
  if (this->leaving && this->exitIcons && !this->exitNotified) {
    this->leaveTime += delta;
    if (this->leaveTime >= ICON_EXIT_DURATION) {
      this->exitNotified = true;
      if (this->callbacks.exitFinished != nullptr)
        this->callbacks.exitFinished(this);
    }
  }
  this->newWiggleTimer += delta;
  if (this->newWiggleTimer >= NEW_WIGGLE_INTERVAL)
    this->newWiggleTimer -= NEW_WIGGLE_INTERVAL;
  this->inputDelay = std::max(0.0f, this->inputDelay - delta);
  this->shakeTime = std::max(0.0f, this->shakeTime - delta);
  this->panelEase = approach(this->panelEase, this->showingPanel ? 1.0f : 0.0f,
                             delta * PANEL_EASE_SPEED);
  if (this->markerHidden && this->callbacks.isCameraIdle != nullptr &&
      this->callbacks.isCameraIdle())
    this->markerHidden = false;
  this->flipEase = approach(this->flipEase, this->showingPanel ? 1.0f : 0.0f,
                            delta / FLIP_DURATION);
  this->scarfEase = approach(
      this->scarfEase, (!this->showingPanel && !this->leaving) ? 1.0f : 0.0f,
      delta * SCARF_EASE_SPEED);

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
    const float enterProgress = std::clamp(
        (this->enterTime - static_cast<float>(i) * ICON_ENTER_STAGGER) /
            ICON_ENTER_DURATION,
        0.0f, 1.0f);
    if (this->leaving && this->exitIcons) {
      const float exitProgress =
          std::min(1.0f, this->leaveTime / ICON_EXIT_DURATION);
      icon.y =
          icon.leaveFromY + (ICON_HIDDEN_Y - icon.leaveFromY) * exitProgress;
    } else if (!this->showingPanel && enterProgress < 1.0f) {
      icon.y =
          ICON_HIDDEN_Y +
          (this->idleY(static_cast<int>(i)) - ICON_HIDDEN_Y) * enterProgress;
    } else {
      icon.y = approach(icon.y, targetY, delta * ICON_MOVE_SPEED);
    }
    icon.sizeEase = approach(
        icon.sizeEase, static_cast<int>(i) == this->selectedIndex ? 1.0f : 0.0f,
        delta * ICON_SIZE_EASE_SPEED);
  }
}

void ChapterSelectLayer::drawIcon(Canvas2D &canvas, int index,
                                  int depth) const {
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
  const float x =
      icon.x + (index == this->selectedIndex ? this->shakeOffset() : 0.0f);
  const float y = icon.y;
  const float size = ICON_IDLE_SIZE + (ICON_SELECTED_SIZE - ICON_IDLE_SIZE) *
                                          Easing::cubicInOut(icon.sizeEase);

  if (!unlocked) {
    drawCentered(canvas, *front, x, y, size / front->getWidth(),
                 Color::WHITE.withAlpha(0.35f), depth);
    const Subtexture *lock = this->atlas->get("areas/lock");
    if (lock != nullptr)
      drawCentered(canvas, *lock, x, y, 60.0f / lock->getWidth(),
                   Color::WHITE.withAlpha(0.85f), depth - 1);
    return;
  }

  const Subtexture *sprite = front;
  float flipX = 1.0f;
  float flipY = 1.0f;
  float angle = 0.0f;
  const bool flipping = index == this->selectedIndex && this->flipEase > 0.0f &&
                        this->flipEase < 1.0f;
  if (flipping) {
    const float phase = Easing::sineInOut(this->flipEase);
    const float bulge =
        1.0f + (phase < 0.5f ? phase * 2.0f : (1.0f - phase) * 2.0f);
    flipX = std::cos(phase * 6.2831853f) * bulge;
    flipY = bulge;
    const float upDown = phase < 0.5f ? phase * 2.0f : (1.0f - phase) * 2.0f;
    angle = -upDown * 15.0f * 3.14159265f / 180.0f;
    if (flipX < 0.0f) {
      const Subtexture *back = this->atlas->get(chapter.iconBack);
      if (back != nullptr)
        sprite = back;
    }
  }

  const float scaleX = size / sprite->getWidth() * flipX;
  const float scaleY = size / sprite->getWidth() * flipY;
  const float frameWidth = sprite->getSourceWidth();
  const float frameHeight = sprite->getSourceHeight();
  canvas.push(x - frameWidth * scaleX * 0.5f, y - frameHeight * scaleY * 0.5f,
              scaleX, scaleY);
  if (angle != 0.0f)
    canvas.drawRotated(*sprite, frameWidth * 0.5f, frameHeight * 0.5f, angle,
                       Color::WHITE, depth);
  else
    canvas.draw(*sprite, 0.0f, 0.0f, Color::WHITE, depth);
  canvas.pop();

  if (!this->isChapterNew(index))
    return;
  const Subtexture *badge = this->atlas->get("areas/new");
  if (badge == nullptr)
    return;
  float bounce = 0.0f;
  if (this->newWiggleTimer < NEW_WIGGLE_DURATION) {
    const float progress = this->newWiggleTimer / NEW_WIGGLE_DURATION;
    bounce = std::abs(std::sin(progress * 3.14159265f)) * NEW_WIGGLE_HEIGHT;
  }
  drawCentered(canvas, *badge, x + front->getWidth() * 0.25f,
               y - front->getHeight() * 0.25f - bounce, 1.0f, Color::WHITE,
               depth - 1);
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
                       card->getX(),
                       card->getY() + card->getHeight() - cardHeight);
    cropped.setOffsetX(card->getOffsetX());
    cropped.setOffsetY(card->getOffsetY());
    canvas.draw(cropped, x, y + PANEL_CARD_TOP_OFFSET_Y + cardTop->getHeight(),
                Color::WHITE, PANEL_DEPTH);
  }

  if (title != nullptr)
    canvas.draw(*title, x + PANEL_TITLE_OFFSET_X, y, chapter->titleBaseColor,
                PANEL_TITLE_DEPTH);
  if (accent != nullptr)
    canvas.draw(*accent, x + PANEL_TITLE_OFFSET_X, y, chapter->titleAccentColor,
                PANEL_TITLE_DEPTH);

  const float titleRightX = x + PANEL_ICON_OFFSET_X - 100.0f;
  const Color titleTextColor = chapter->titleTextColor.withAlpha(0.8f);
  if (chapter->interlude) {
    drawTextRightCenteredDepth(canvas, *this->font, chapter->name, titleRightX,
                               y + PANEL_ICON_OFFSET_Y, 0.75f, titleTextColor,
                               PANEL_CONTENT_DEPTH);
  } else {
    drawTextRightCenteredDepth(canvas, *this->font, chapter->name, titleRightX,
                               y + 62.0f, 0.75f, titleTextColor,
                               PANEL_CONTENT_DEPTH);

    char chapterBuffer[32];
    std::snprintf(chapterBuffer, sizeof(chapterBuffer), "第 %02d 章",
                  chapter->id);
    drawTextRightCenteredDepth(
        canvas, *this->font, chapterBuffer, titleRightX, y + 106.0f, 0.45f,
        chapter->titleAccentColor.withAlpha(0.8f), PANEL_CONTENT_DEPTH);
  }

  const float statsX = x + PANEL_CONTENT_X;
  const float statsY = y + 290.0f;
  if (height > PANEL_BASE_HEIGHT) {
    const Subtexture *skull = this->atlas->get("collectables/skullBlue");
    if (skull != nullptr)
      drawCentered(canvas, *skull, statsX - 140.0f, statsY, 0.8f, Color::WHITE,
                   PANEL_CONTENT_DEPTH);

    drawTextRightCenteredDepth(
        canvas, *this->font, std::to_string(stats.deaths), statsX + 20.0f,
        statsY, 0.65f, Color::WHITE, PANEL_CONTENT_DEPTH);
    drawTextRightCenteredDepth(
        canvas, *this->font, "时间 " + formatPlayTime(stats.playTimeSeconds),
        statsX + 190.0f, statsY, 0.5f, Color::WHITE.withAlpha(0.85f),
        PANEL_CONTENT_DEPTH);
    drawTextRightCenteredDepth(
        canvas, *this->font, "已通关", statsX + 190.0f, statsY + 60.0f, 0.5f,
        chapter->titleAccentColor.withAlpha(0.9f), PANEL_CONTENT_DEPTH);
  }

  const std::string optionLabel = chapter->interlude ? "开始" : "攀登";
  drawTextCenteredDepth(canvas, *this->font, optionLabel, x + PANEL_CONTENT_X,
                        y + height - 12.0f, 0.5f, BLACK_TEXT.withAlpha(0.8f),
                        PANEL_CONTENT_DEPTH);

  const float optionX = x + PANEL_CONTENT_X;
  const float optionY = y + 128.0f + height;
  if (tab != nullptr)
    drawCentered(canvas, *tab, optionX, optionY + 10.0f, 1.0f, TAB_COLOR,
                 PANEL_TITLE_DEPTH);
  if (play != nullptr && tab != nullptr) {
    const float scale = (tab->getWidth() - 50.0f) / play->getWidth();
    drawCentered(canvas, *play, optionX, optionY, scale, Color::WHITE,
                 PANEL_CONTENT_DEPTH);
  }
}

void ChapterSelectLayer::drawHints(Canvas2D &canvas) const {
  if (this->hintFont == nullptr)
    return;

  const std::string hint =
      this->showingPanel ? "C 确定    X 返回" : "← → 选择    C 确定    X 返回";
  drawTextRightCenteredDepth(canvas, *this->hintFont, hint, 1880.0f, 1024.0f,
                             0.45f, Color::WHITE.withAlpha(0.85f), HINT_DEPTH);
}

void ChapterSelectLayer::drawMarker(Canvas2D &canvas) const {
  if (this->leaving || this->markerHidden ||
      this->callbacks.markerScreenPosition == nullptr)
    return;

  const ChapterData *chapter = this->selectedChapter();
  if (chapter == nullptr ||
      static_cast<std::size_t>(this->selectedIndex) >= this->unlocked.size() ||
      !this->unlocked[static_cast<std::size_t>(this->selectedIndex)])
    return;
  float x = 0.0f;
  float y = 0.0f;
  if (!this->callbacks.markerScreenPosition(this->selectedIndex, x, y))
    return;

  Texture *texture = chapter->id >= 7 ? this->markerNoBackpackTexture
                                      : this->markerBackpackTexture;
  if (texture == nullptr)
    return;

  const float width =
      MARKER_DRAW_HEIGHT * MARKER_FRAME_WIDTH / MARKER_FRAME_HEIGHT;
  const float texWidth = static_cast<float>(texture->getWidth());
  const float texHeight = static_cast<float>(texture->getHeight());
  const int frame = static_cast<int>(this->markerTime * MARKER_FRAME_SPEED) %
                    MARKER_FRAME_COUNT;
  const float u0 = static_cast<float>(frame * MARKER_FRAME_WIDTH) / texWidth;
  const float u1 =
      static_cast<float>((frame + 1) * MARKER_FRAME_WIDTH) / texWidth;
  const float bob = std::sin(this->markerTime * 2.0f) * 2.0f;
  canvas.drawRegion(
      *texture, x - width * 0.5f, y - MARKER_DRAW_HEIGHT * 0.5f + bob, width,
      MARKER_DRAW_HEIGHT, u0, 0.0f, u1, 1.0f, Color::WHITE, MARKER_DEPTH);
}

void ChapterSelectLayer::drawScarf(Canvas2D &canvas) const {
  if (this->atlas == nullptr || this->scarfEase <= 0.0f)
    return;

  const Subtexture *scarf = this->atlas->get("areas/hover");
  if (scarf == nullptr || scarf->getTexture() == nullptr)
    return;

  Texture *texture = scarf->getTexture();
  const float texWidth = static_cast<float>(texture->getWidth());
  const float texHeight = static_cast<float>(texture->getHeight());
  const float width = scarf->getWidth();
  const float height = scarf->getHeight();
  const int segments = static_cast<int>(height / SCARF_SEGMENT_HEIGHT);
  const float top = -height * Easing::cubicInOut(1.0f - this->scarfEase);

  for (int i = 0; i < segments; i++) {
    const float progress = static_cast<float>(i) / static_cast<float>(segments);
    const float bend = Easing::cubicIn(progress);
    const float offsetX =
        bend * std::sin(this->time * 4.0f + static_cast<float>(i) * 0.05f) *
            4.0f -
        bend * 16.0f;
    const float y = top + static_cast<float>(i) * SCARF_SEGMENT_HEIGHT;
    const float v0 =
        (scarf->getY() + static_cast<float>(i) * SCARF_SEGMENT_HEIGHT) /
        texHeight;
    const float v1 =
        (scarf->getY() +
         std::min(static_cast<float>(i + 1) * SCARF_SEGMENT_HEIGHT, height)) /
        texHeight;
    const float u0 = scarf->getX() / texWidth;
    const float u1 = (scarf->getX() + width) / texWidth;
    canvas.drawRegion(*texture, CENTER_X + offsetX - width * 0.5f, y, width,
                      SCARF_SEGMENT_HEIGHT, u0, v0, u1, v1, Color::WHITE,
                      SCARF_DEPTH);
  }
}

void ChapterSelectLayer::draw(Canvas2D &canvas) const {
  if (this->atlas == nullptr)
    return;

  // 原版 OuiChapterSelect.Leave 会先把章节界面本身隐藏，只留下场中的图标。
  const bool exitingToMenu = this->leaving && this->exitIcons;
  if (!exitingToMenu) {
    this->drawMarker(canvas);
    this->drawScarf(canvas);
    if (this->panelEase > 0.0f)
      this->drawPanel(canvas);
  }

  for (std::size_t i = 0; i < this->icons.size(); i++) {
    const int depth = static_cast<int>(i) == this->selectedIndex
                          ? SELECTED_ICON_DEPTH
                          : ICON_DEPTH;
    this->drawIcon(canvas, static_cast<int>(i), depth);
  }
  if (!exitingToMenu)
    this->drawHints(canvas);
}

} // namespace celeste::game
