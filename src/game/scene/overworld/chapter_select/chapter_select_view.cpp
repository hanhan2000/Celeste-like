#include "game/scene/overworld/chapter_select/chapter_select_view.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/easing.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "game/asset/texture_atlas.h"
#include "game/scene/overworld/chapter_select/chapter_select_layout.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::game::chapter_select_layout;
using namespace celeste::render;

namespace {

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

const Color TAB_COLOR = Color::fromHex(0x3c6180);
const Color BLACK_TEXT = Color::fromHex(0x000000);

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

const ChapterData *selectedChapter(const ChapterSelectViewState &state) {
  if (state.selectedIndex < 0 ||
      static_cast<std::size_t>(state.selectedIndex) >=
          state.chapters.size())
    return nullptr;
  return &state.chapters[static_cast<std::size_t>(state.selectedIndex)];
}

bool isChapterNew(const ChapterSelectViewState &state, int index) {
  if (index < 0 ||
      static_cast<std::size_t>(index) >= state.unlocked.size() ||
      !state.unlocked[static_cast<std::size_t>(index)] ||
      index == state.selectedIndex || state.showingPanel || state.leaving)
    return false;

  int latestUnlocked = -1;
  for (std::size_t i = 0; i < state.unlocked.size(); i++) {
    if (state.unlocked[i])
      latestUnlocked = static_cast<int>(i);
  }
  if (index != latestUnlocked)
    return false;

  ChapterPanelStats stats;
  if (state.callbacks.getStats != nullptr)
    stats = state.callbacks.getStats(index);
  return stats.playTimeSeconds <= 0.0;
}

} // namespace

bool ChapterSelectView::load(AssetScope &assets) {
  this->atlas = assets.load<TextureAtlas>(ATLAS_PATH);
  this->font = assets.load<BitmapFont>(FONT_PATH);
  this->hintFont = assets.load<BitmapFont>(HINT_FONT_PATH);
  this->markerBackpackTexture =
      assets.load<Texture>(MARKER_BACKPACK_PATH);
  this->markerNoBackpackTexture =
      assets.load<Texture>(MARKER_NO_BACKPACK_PATH);
  if (this->atlas == nullptr || this->font == nullptr ||
      this->hintFont == nullptr)
    return false;
  if (this->markerBackpackTexture != nullptr)
    this->markerBackpackTexture->setLinear(true);
  if (this->markerNoBackpackTexture != nullptr)
    this->markerNoBackpackTexture->setLinear(true);
  return true;
}

void ChapterSelectView::draw(Canvas2D &canvas,
                             const ChapterSelectViewState &state) const {
  if (this->atlas == nullptr)
    return;

  // 原版 OuiChapterSelect.Leave 会先把章节界面本身隐藏，只留下场中的图标。
  const bool exitingToMenu = state.leaving && state.exitIcons;
  if (!exitingToMenu) {
    this->drawMarker(canvas, state);
    this->drawScarf(canvas, state);
    if (state.panelEase > 0.0f)
      this->drawPanel(canvas, state);
  }

  for (std::size_t i = 0; i < state.icons.size(); i++) {
    const int depth = static_cast<int>(i) == state.selectedIndex
                          ? SELECTED_ICON_DEPTH
                          : ICON_DEPTH;
    this->drawIcon(canvas, state, static_cast<int>(i), depth);
  }
  if (!exitingToMenu)
    this->drawHints(canvas, state);
}

void ChapterSelectView::drawIcon(Canvas2D &canvas,
                                 const ChapterSelectViewState &state,
                                 int index, int depth) const {
  if (this->atlas == nullptr || index < 0 ||
      static_cast<std::size_t>(index) >= state.chapters.size() ||
      static_cast<std::size_t>(index) >= state.icons.size())
    return;

  const ChapterData &chapter = state.chapters[static_cast<std::size_t>(index)];
  const ChapterSelectIconVisual &icon =
      state.icons[static_cast<std::size_t>(index)];
  const Subtexture *front = this->atlas->get(chapter.icon);
  if (front == nullptr)
    return;

  const bool unlocked = state.unlocked[static_cast<std::size_t>(index)];
  const float x =
      icon.x + (index == state.selectedIndex ? shakeOffset(state.shakeTime)
                                             : 0.0f);
  const float y = icon.y;
  const float size = ICON_IDLE_SIZE +
                     (ICON_SELECTED_SIZE - ICON_IDLE_SIZE) *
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
  const bool flipping = index == state.selectedIndex &&
                        state.flipEase > 0.0f && state.flipEase < 1.0f;
  if (flipping) {
    const float phase = Easing::sineInOut(state.flipEase);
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

  if (!isChapterNew(state, index))
    return;
  const Subtexture *badge = this->atlas->get("areas/new");
  if (badge == nullptr)
    return;
  float bounce = 0.0f;
  if (state.newWiggleTimer < NEW_WIGGLE_DURATION) {
    const float progress = state.newWiggleTimer / NEW_WIGGLE_DURATION;
    bounce = std::abs(std::sin(progress * 3.14159265f)) * NEW_WIGGLE_HEIGHT;
  }
  drawCentered(canvas, *badge, x + front->getWidth() * 0.25f,
               y - front->getHeight() * 0.25f - bounce, 1.0f, Color::WHITE,
               depth - 1);
}

void ChapterSelectView::drawPanel(Canvas2D &canvas,
                                  const ChapterSelectViewState &state) const {
  const ChapterData *chapter = selectedChapter(state);
  if (chapter == nullptr || this->atlas == nullptr)
    return;

  ChapterPanelStats stats;
  if (state.callbacks.getStats != nullptr)
    stats = state.callbacks.getStats(state.selectedIndex);

  const float x = panelX(state.panelEase);
  const float y = PANEL_Y;
  const float height = panelHeight(chapter, stats);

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

void ChapterSelectView::drawHints(Canvas2D &canvas,
                                  const ChapterSelectViewState &state) const {
  if (this->hintFont == nullptr)
    return;

  const std::string hint =
      state.showingPanel ? "C 确定    X 返回" : "← → 选择    C 确定    X 返回";
  drawTextRightCenteredDepth(canvas, *this->hintFont, hint, 1880.0f, 1024.0f,
                             0.45f, Color::WHITE.withAlpha(0.85f), HINT_DEPTH);
}

void ChapterSelectView::drawMarker(Canvas2D &canvas,
                                   const ChapterSelectViewState &state) const {
  if (state.leaving || state.markerHidden ||
      state.callbacks.markerScreenPosition == nullptr)
    return;

  const ChapterData *chapter = selectedChapter(state);
  if (chapter == nullptr ||
      static_cast<std::size_t>(state.selectedIndex) >= state.unlocked.size() ||
      !state.unlocked[static_cast<std::size_t>(state.selectedIndex)])
    return;
  float x = 0.0f;
  float y = 0.0f;
  if (!state.callbacks.markerScreenPosition(state.selectedIndex, x, y))
    return;

  Texture *texture = chapter->id >= 7 ? this->markerNoBackpackTexture
                                      : this->markerBackpackTexture;
  if (texture == nullptr)
    return;

  const float width =
      MARKER_DRAW_HEIGHT * MARKER_FRAME_WIDTH / MARKER_FRAME_HEIGHT;
  const float texWidth = static_cast<float>(texture->getWidth());
  const float texHeight = static_cast<float>(texture->getHeight());
  const int frame = static_cast<int>(state.markerTime * MARKER_FRAME_SPEED) %
                    MARKER_FRAME_COUNT;
  const float u0 = static_cast<float>(frame * MARKER_FRAME_WIDTH) / texWidth;
  const float u1 =
      static_cast<float>((frame + 1) * MARKER_FRAME_WIDTH) / texWidth;
  const float bob = std::sin(state.markerTime * 2.0f) * 2.0f;
  canvas.drawRegion(
      *texture, x - width * 0.5f, y - MARKER_DRAW_HEIGHT * 0.5f + bob, width,
      MARKER_DRAW_HEIGHT, u0, 0.0f, u1, 1.0f, Color::WHITE, MARKER_DEPTH);
}

void ChapterSelectView::drawScarf(Canvas2D &canvas,
                                  const ChapterSelectViewState &state) const {
  if (this->atlas == nullptr || state.scarfEase <= 0.0f)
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
  const float top = -height * Easing::cubicInOut(1.0f - state.scarfEase);

  for (int i = 0; i < segments; i++) {
    const float progress = static_cast<float>(i) / static_cast<float>(segments);
    const float bend = Easing::cubicIn(progress);
    const float offsetX =
        bend * std::sin(state.time * 4.0f + static_cast<float>(i) * 0.05f) *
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

} // namespace celeste::game
