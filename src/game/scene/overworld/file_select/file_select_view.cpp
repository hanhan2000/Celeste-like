#include "game/scene/overworld/file_select/file_select_view.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/easing.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "game/asset/texture_atlas.h"
#include "game/save/save_data.h"
#include "game/scene/overworld/file_select/assist_mode_panel.h"
#include "game/scene/overworld/file_select/file_select_layout.h"
#include "game/scene/overworld/file_select/name_entry_panel.h"
#include "game/ui/ui_draw.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::game::file_select_layout;
using namespace celeste::render;

namespace {

constexpr float SPLIT_DISTANCE = 360.0f;

constexpr float CARD_PORTRAIT_CENTER_X = -236.0f;
constexpr float CARD_TEXT_CENTER_X = 108.0f;
constexpr float CARD_NAME_Y = -32.0f;
constexpr float CARD_AREA_Y = -10.0f;
constexpr float CARD_NEW_NAME_Y = 32.0f;
constexpr float CARD_NAME_MAX_WIDTH = 440.0f;
constexpr float CARD_AREA_SCALE = 0.8f;
constexpr float PORTRAIT_SIZE = 200.0f;

constexpr float BUTTON_START_Y = -150.0f;
constexpr float BUTTON_SPREAD_Y = 350.0f;
constexpr float BUTTON_GAP = 15.0f;
constexpr float BUTTON_SELECT_SCALE = 0.8f;

constexpr float TICKET_STATS_Y = 68.0f;
constexpr float TICKET_DEATHS_X = -280.0f;
constexpr float TICKET_SKULL_X = 30.0f;
constexpr float TICKET_X_SYMBOL_X = 62.0f;
constexpr float TICKET_TIME_RIGHT_X = 320.0f;
constexpr float TIME_LONG_SCALE = 0.725f;

constexpr float WIGGLE_DISTANCE = 8.0f;
constexpr float DELETE_WIGGLE_DISTANCE = 1.2f;
constexpr float DELETE_OVERLAY_ALPHA = 0.9f;

constexpr const char *ATLAS_PATH = "atlases/FileSelect0/index.json";
constexpr const char *GUI_ATLAS_PATH = "atlases/Gui0/index.json";
constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *BUTTON_FONT_PATH = "fonts/chinese_outline.json";
constexpr const char *PORTRAIT_PATH = "ui/file_select/portrait_madeline.png";

const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);
const Color TEXT_BLACK = Color::fromHex(0x000000);
const Color DELETED_OPTION_COLOR = Color::fromHex(0x808080);
const Color DELETE_FAILED_COLOR = Color::fromHex(0xDB7093);

std::string formatPlayTime(double seconds) {
  const long long total = static_cast<long long>(std::max(0.0, seconds));
  const long long hours = total / 3600;
  const long long minutes = total % 3600 / 60;
  const long long remainingSeconds = total % 60;

  char buffer[32];
  if (hours > 0)
    std::snprintf(buffer, sizeof(buffer), "%lld:%02lld:%02lld", hours, minutes,
                  remainingSeconds);
  else
    std::snprintf(buffer, sizeof(buffer), "%02lld:%02lld", minutes,
                  remainingSeconds);
  return buffer;
}

} // namespace

bool FileSelectView::preload(AssetScope &assets) {
  return assets.load<TextureAtlas>(ATLAS_PATH) != nullptr &&
         assets.load<TextureAtlas>(GUI_ATLAS_PATH) != nullptr &&
         assets.load<BitmapFont>(FONT_PATH) != nullptr &&
         assets.load<BitmapFont>(BUTTON_FONT_PATH) != nullptr &&
         assets.load<Texture>(PORTRAIT_PATH) != nullptr;
}

bool FileSelectView::load(AssetScope &assets) {
  TextureAtlas *atlas = assets.load<TextureAtlas>(ATLAS_PATH);
  TextureAtlas *guiAtlas = assets.load<TextureAtlas>(GUI_ATLAS_PATH);
  if (atlas == nullptr || guiAtlas == nullptr)
    return false;

  this->cardSprite = atlas->get("card");
  this->ticketSprite = atlas->get("ticket");
  this->portraitOverlaySprite = atlas->get("portraitOverlay");
  this->assistSprite = atlas->get("assist");
  this->variantsSprite = atlas->get("variants");
  this->skullSprite = guiAtlas->get("collectables/skullBlue");
  this->xSprite = guiAtlas->get("x");
  this->font = assets.load<BitmapFont>(FONT_PATH);
  this->buttonFont = assets.load<BitmapFont>(BUTTON_FONT_PATH);
  this->portrait = assets.load<Texture>(PORTRAIT_PATH);

  if (this->portrait != nullptr)
    this->portrait->setLinear(true);

  return this->font != nullptr && this->buttonFont != nullptr &&
         this->cardSprite != nullptr && this->ticketSprite != nullptr &&
         this->portraitOverlaySprite != nullptr &&
         this->assistSprite != nullptr && this->variantsSprite != nullptr &&
         this->skullSprite != nullptr && this->xSprite != nullptr &&
         this->portrait != nullptr;
}

void FileSelectView::draw(Canvas2D &canvas,
                          const FileSelectViewState &state) const {
  if (this->font == nullptr || this->buttonFont == nullptr ||
      this->cardSprite == nullptr || this->ticketSprite == nullptr)
    return;

  for (int i = 0; i < FILE_SELECT_SLOT_COUNT; i++) {
    if (state.visuals[i].visible)
      this->drawSlot(canvas, state, i);
  }

  if (state.overlay == FileSelectOverlay::Delete ||
      state.deletingEase > 0.0f)
    this->drawDeleteConfirmation(canvas, state);

  if (state.overlay == FileSelectOverlay::Rename &&
      state.nameEntry != nullptr)
    state.nameEntry->draw(canvas, *this->font, *this->buttonFont);

  if (state.overlay == FileSelectOverlay::Assist &&
      state.assistPanel != nullptr)
    state.assistPanel->draw(canvas, *this->font, *this->buttonFont);

  if (state.screenFlash > 0.0f)
    canvas.drawRect(-10.0f, -10.0f, SCREEN_WIDTH + 20.0f,
                    SCREEN_HEIGHT + 20.0f,
                    Color::WHITE.withAlpha(Easing::cubicOut(state.screenFlash)),
                    UI_DEPTH);
}

void FileSelectView::drawSlot(Canvas2D &canvas,
                              const FileSelectViewState &state,
                              int index) const {
  const FileSelectSlotVisual &visual = state.visuals[index];
  const FileSelectSlot &slot = state.slots[index];
  const float split = Easing::cubicInOut(visual.highlightEase);

  if (index == state.slotIndex)
    this->drawButtons(canvas, state, visual);

  this->drawTicket(canvas, slot, visual.x + split * SPLIT_DISTANCE, visual.y);
  this->drawCard(canvas, slot, visual.x - split * SPLIT_DISTANCE, visual.y,
                 slot.status == FileSelectSlot::Status::Empty
                     ? visual.selectedEase
                     : 1.0f);
}

void FileSelectView::drawTicket(Canvas2D &canvas, const FileSelectSlot &slot,
                                float centerX, float centerY) const {
  drawSubtextureCentered(canvas, *this->ticketSprite, centerX, centerY,
                         Color::WHITE);

  if (slot.status == FileSelectSlot::Status::Empty) {
    drawTextCentered(canvas, *this->font, "新游戏", centerX, centerY, 1.0f,
                     TEXT_BLACK.withAlpha(0.8f));
    return;
  }

  if (slot.status == FileSelectSlot::Status::Corrupted) {
    drawTextCentered(canvas, *this->font, "存档损坏", centerX, centerY, 1.0f,
                     TEXT_BLACK.withAlpha(0.8f));
    return;
  }

  const float statsY = centerY + TICKET_STATS_Y;
  const float deathsX = centerX + TICKET_DEATHS_X;
  drawSubtextureCentered(canvas, *this->skullSprite, deathsX + TICKET_SKULL_X,
                         statsY, Color::WHITE);

  const float xCenterX =
      deathsX + TICKET_X_SYMBOL_X + this->xSprite->getSourceWidth() * 0.5f;
  drawSubtextureCentered(canvas, *this->xSprite, xCenterX, statsY + 2.0f,
                         Color::WHITE);

  const float amountLeftX =
      deathsX + TICKET_X_SYMBOL_X + this->xSprite->getSourceWidth() + 2.0f;
  drawTextLeftCentered(canvas, *this->buttonFont, std::to_string(slot.deaths),
                       amountLeftX, statsY, 1.0f, Color::WHITE);

  const bool hasHours = slot.playTimeSeconds >= 3600.0;
  const float timeScale = hasHours ? TIME_LONG_SCALE : 1.0f;
  drawTextRightCentered(canvas, *this->font,
                        formatPlayTime(slot.playTimeSeconds),
                        centerX + TICKET_TIME_RIGHT_X, statsY, timeScale,
                        TEXT_BLACK.withAlpha(0.6f));
}

void FileSelectView::drawCard(Canvas2D &canvas, const FileSelectSlot &slot,
                              float centerX, float centerY,
                              float alpha) const {
  if (slot.status != FileSelectSlot::Status::Corrupted) {
    if (slot.assistMode && this->assistSprite != nullptr)
      drawSubtextureCentered(canvas, *this->assistSprite, centerX, centerY,
                             Color::WHITE.withAlpha(alpha));
    else if (slot.variantMode && this->variantsSprite != nullptr)
      drawSubtextureCentered(canvas, *this->variantsSprite, centerX, centerY,
                             Color::WHITE.withAlpha(alpha));
  }

  drawSubtextureCentered(canvas, *this->cardSprite, centerX, centerY,
                         Color::WHITE);

  if (slot.status == FileSelectSlot::Status::Corrupted) {
    drawTextCentered(canvas, *this->font, "读取失败", centerX, centerY, 1.0f,
                     TEXT_BLACK.withAlpha(0.8f));
    return;
  }

  if (slot.status == FileSelectSlot::Status::Empty && alpha <= 0.0f)
    return;

  this->drawPortrait(canvas, centerX + CARD_PORTRAIT_CENTER_X, centerY, alpha);

  const std::string name = slot.playerName.empty()
                               ? std::string(DEFAULT_PLAYER_NAME)
                               : slot.playerName;
  const float nameWidth = canvas.measureString(*this->font, name);
  const float nameScale =
      nameWidth > CARD_NAME_MAX_WIDTH ? CARD_NAME_MAX_WIDTH / nameWidth : 1.0f;
  const bool empty = slot.status == FileSelectSlot::Status::Empty;
  drawTextBottomCentered(canvas, *this->font, name,
                         centerX + CARD_TEXT_CENTER_X,
                         centerY + (empty ? CARD_NEW_NAME_Y : CARD_NAME_Y),
                         nameScale, TEXT_BLACK.withAlpha(0.8f * alpha));

  if (empty || slot.areaName.empty())
    return;

  const float areaWidth = canvas.measureString(*this->font, slot.areaName);
  const float areaScale =
      std::min(CARD_AREA_SCALE, CARD_NAME_MAX_WIDTH / areaWidth);
  drawTextCentered(canvas, *this->font, slot.areaName,
                   centerX + CARD_TEXT_CENTER_X, centerY + CARD_AREA_Y,
                   areaScale, TEXT_BLACK.withAlpha(0.6f));
}

void FileSelectView::drawPortrait(Canvas2D &canvas, float centerX,
                                  float centerY, float alpha) const {
  if (this->portrait == nullptr)
    return;

  canvas.draw(*this->portrait, centerX - PORTRAIT_SIZE * 0.5f,
              centerY - PORTRAIT_SIZE * 0.5f, PORTRAIT_SIZE, PORTRAIT_SIZE,
              Color::WHITE.withAlpha(alpha), UI_DEPTH);

  if (this->portraitOverlaySprite != nullptr)
    drawSubtextureCentered(canvas, *this->portraitOverlaySprite, centerX,
                           centerY, Color::WHITE.withAlpha(alpha));
}

void FileSelectView::drawButtons(Canvas2D &canvas,
                                 const FileSelectViewState &state,
                                 const FileSelectSlotVisual &visual) const {
  if (visual.selectedEase <= 0.0f)
    return;

  const int count = static_cast<int>(state.buttons.size());
  const float lineHeight = this->buttonFont->getLineHeight();
  const float wiggle = state.wiggle * WIGGLE_DISTANCE;
  float y = visual.y + BUTTON_START_Y + BUTTON_SPREAD_Y * visual.selectedEase;

  for (int i = 0; i < count; i++) {
    const FileSelectButton &button = state.buttons[i];
    const bool selected =
        i == state.buttonIndex && state.overlay != FileSelectOverlay::Delete;
    const Color color =
        selected ? (state.selectionFlashAlternate ? SELECTED_COLOR_B
                                                  : SELECTED_COLOR_A)
                 : Color::WHITE;
    drawTextTopCentered(canvas, *this->buttonFont, button.label,
                        visual.x + (selected ? wiggle : 0.0f), y, button.scale,
                        color);
    y += lineHeight * button.scale + BUTTON_GAP;
  }
}

void FileSelectView::drawDeleteConfirmation(
    Canvas2D &canvas, const FileSelectViewState &state) const {
  const float ease = Easing::cubicOut(state.deletingEase);
  const float lineHeight = this->buttonFont->getLineHeight();

  canvas.drawRect(-10.0f, -10.0f, SCREEN_WIDTH + 20.0f, SCREEN_HEIGHT + 20.0f,
                  TEXT_BLACK.withAlpha(DELETE_OVERLAY_ALPHA * ease), UI_DEPTH);

  drawTextBottomCentered(canvas, *this->buttonFont, "确定要删除吗？", CENTER_X,
                         CENTER_Y - 16.0f - 64.0f * (1.0f - ease), 1.0f,
                         Color::WHITE.withAlpha(ease));

  const float wiggle = state.wiggle * WIGGLE_DISTANCE * DELETE_WIGGLE_DISTANCE *
                       ease;
  const float optionsY = CENTER_Y + 16.0f + 64.0f * (1.0f - ease);

  const bool yesSelected =
      state.overlay == FileSelectOverlay::Delete && state.deleteIndex == 0;
  const bool noSelected =
      state.overlay == FileSelectOverlay::Delete && state.deleteIndex == 1;
  const Color highlightColor = state.selectionFlashAlternate
                                   ? SELECTED_COLOR_B
                                   : SELECTED_COLOR_A;

  drawTextTopCentered(
      canvas, *this->buttonFont, "是", CENTER_X + (yesSelected ? wiggle : 0.0f),
      optionsY, BUTTON_SELECT_SCALE,
      (yesSelected ? highlightColor : DELETED_OPTION_COLOR).withAlpha(ease));
  drawTextTopCentered(
      canvas, *this->buttonFont, "否", CENTER_X + (noSelected ? wiggle : 0.0f),
      optionsY + lineHeight, BUTTON_SELECT_SCALE,
      (noSelected ? highlightColor : DELETED_OPTION_COLOR).withAlpha(ease));

  if (state.failedDeleteEase <= 0.0f)
    return;

  const bool shaking =
      state.failedDeleteEase < 1.0f && state.failedDeleteTimer > 0.0f;
  const float shakeX = shaking ? std::sin(state.time * 90.0f) * 5.0f : 0.0f;
  const float shakeY = shaking ? std::cos(state.time * 70.0f) * 5.0f : 0.0f;
  const float failureScale = 0.8f + 0.2f * (1.0f - state.failedDeleteEase);

  drawTextTopCentered(canvas, *this->buttonFont, "删除失败", CENTER_X + shakeX,
                      CENTER_Y + 440.0f - 100.0f * ease + shakeY, failureScale,
                      DELETE_FAILED_COLOR.withAlpha(state.failedDeleteEase *
                                                    ease));
}

} // namespace celeste::game
