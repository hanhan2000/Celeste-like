#include "game/scene/overworld/file_select/file_select_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/easing.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/texture.h"
#include "engine/scene/scene_layer_context.h"
#include "game/asset/texture_atlas.h"
#include "game/save/save_data.h"
#include "game/ui/ui_draw.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;

namespace {

constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr float CENTER_X = 960.0f;
constexpr float CENTER_Y = 540.0f;
constexpr float IDLE_SPACING = 310.0f;
constexpr float SELECTED_Y = 440.0f;
constexpr float SPLIT_DISTANCE = 360.0f;

constexpr float SLOT_MOVE_DURATION = 0.25f;
constexpr float SLOT_SHOW_STAGGER = 0.02f;
constexpr float HIGHLIGHT_DELAY = 0.35f;
constexpr float HIGHLIGHT_SPEED = 4.0f;
constexpr float INPUT_DELAY = 0.1f;
constexpr float ENTER_DURATION =
    SLOT_MOVE_DURATION + SLOT_SHOW_STAGGER * (FileSelectLayer::SLOT_COUNT - 1);
constexpr float SELECTION_FLASH_INTERVAL = 0.1f;
constexpr float WIGGLE_DURATION = 0.4f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float WIGGLE_DISTANCE = 8.0f;
constexpr float DELETE_WIGGLE_DISTANCE = 1.2f;
constexpr float DELETE_FAILED_DURATION = 3.0f;
constexpr float DELETE_OVERLAY_ALPHA = 0.9f;
constexpr float CUBE_RESPONSE_SPEED = 4.0f;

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
constexpr float SMALL_BUTTON_SCALE = 0.7f;
constexpr float BUTTON_SELECT_SCALE = 0.8f;

constexpr float TICKET_STATS_Y = 68.0f;
constexpr float TICKET_DEATHS_X = -280.0f;
constexpr float TICKET_SKULL_X = 30.0f;
constexpr float TICKET_X_SYMBOL_X = 62.0f;
constexpr float TICKET_TIME_RIGHT_X = 320.0f;
constexpr float TIME_LONG_SCALE = 0.725f;

constexpr const char *ATLAS_PATH = "atlases/FileSelect0/index.json";
constexpr const char *GUI_ATLAS_PATH = "atlases/Gui0/index.json";
constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *BUTTON_FONT_PATH = "fonts/chinese_outline.json";
constexpr const char *PORTRAIT_PATH = "ui/file_select/portrait_madeline.png";

// 原版 savefile 专用音效尚未导出，先复用现有 UI 音效，后续只需替换路径
constexpr const char *WHOOSH_IN_SOUND_PATH = "audio/sfx/ui/whoosh_list_in.ogg";
constexpr const char *WHOOSH_OUT_SOUND_PATH =
    "audio/sfx/ui/whoosh_list_out.ogg";
constexpr const char *ROLL_UP_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_DOWN_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *BUTTON_SELECT_SOUND_PATH =
    "audio/sfx/ui/button_select.ogg";
constexpr const char *BUTTON_BACK_SOUND_PATH = "audio/sfx/ui/button_back.ogg";
constexpr const char *START_SOUND_PATH = "audio/sfx/ui/button_climb.ogg";
constexpr const char *DELETE_PROMPT_SOUND_PATH =
    "audio/sfx/ui/button_select.ogg";
constexpr const char *DELETE_DONE_SOUND_PATH = "audio/sfx/ui/button_climb.ogg";
constexpr const char *DELETE_FAILED_SOUND_PATH = "audio/sfx/ui/button_back.ogg";
constexpr const char *TOGGLE_ON_SOUND_PATH = "audio/sfx/ui/button_select.ogg";
constexpr const char *TOGGLE_OFF_SOUND_PATH = "audio/sfx/ui/button_back.ogg";

const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);
const Color TEXT_BLACK = Color::fromHex(0x000000);
const Color DELETED_OPTION_COLOR = Color::fromHex(0x808080);
const Color DELETE_FAILED_COLOR = Color::fromHex(0xDB7093);

float approach(float value, float target, float step) {
  if (value < target)
    return std::min(target, value + step);
  if (value > target)
    return std::max(target, value - step);
  return target;
}

float idleY(int index) {
  return CENTER_Y + IDLE_SPACING * static_cast<float>(index - 1);
}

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

FileSelectLayer::FileSelectLayer(FileSelectCallbacks callbacks)
    : callbacks(std::move(callbacks)) {
  this->wiggler.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);
}

FileSelectLayer::~FileSelectLayer() = default;

bool FileSelectLayer::preload(asset::AssetScope &assets) {
  return assets.load<TextureAtlas>(ATLAS_PATH) != nullptr &&
         assets.load<TextureAtlas>(GUI_ATLAS_PATH) != nullptr &&
         assets.load<BitmapFont>(FONT_PATH) != nullptr &&
         assets.load<BitmapFont>(BUTTON_FONT_PATH) != nullptr &&
         assets.load<Texture>(PORTRAIT_PATH) != nullptr;
}

void FileSelectLayer::playSound(const char *path) const {
  if (this->callbacks.soundHandler != nullptr)
    this->callbacks.soundHandler(path);
}

bool FileSelectLayer::isVariantUnlocked() const {
  return this->callbacks.isVariantUnlocked != nullptr &&
         this->callbacks.isVariantUnlocked();
}

bool FileSelectLayer::onLoad(SceneLayerContext &context) {
  TextureAtlas *atlas = context.getAssets().load<TextureAtlas>(ATLAS_PATH);
  TextureAtlas *guiAtlas =
      context.getAssets().load<TextureAtlas>(GUI_ATLAS_PATH);
  if (atlas == nullptr || guiAtlas == nullptr)
    return false;

  this->cardSprite = atlas->get("card");
  this->ticketSprite = atlas->get("ticket");
  this->portraitOverlaySprite = atlas->get("portraitOverlay");
  this->assistSprite = atlas->get("assist");
  this->variantsSprite = atlas->get("variants");
  this->skullSprite = guiAtlas->get("collectables/skullBlue");
  this->xSprite = guiAtlas->get("x");
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);
  this->buttonFont = context.getAssets().load<BitmapFont>(BUTTON_FONT_PATH);
  this->portrait = context.getAssets().load<Texture>(PORTRAIT_PATH);

  if (this->portrait != nullptr)
    this->portrait->setLinear(true);

  if (this->cardSprite == nullptr || this->ticketSprite == nullptr ||
      this->portraitOverlaySprite == nullptr || this->assistSprite == nullptr ||
      this->variantsSprite == nullptr || this->skullSprite == nullptr ||
      this->xSprite == nullptr || this->font == nullptr ||
      this->buttonFont == nullptr || this->portrait == nullptr)
    return false;

  for (int i = 0; i < SLOT_COUNT; i++) {
    if (this->callbacks.loadSlot != nullptr)
      this->slots[i] = this->callbacks.loadSlot(i);
    if (this->slots[i].status != FileSelectSlot::Status::Empty)
      this->hasSlots = true;
  }

  Action up;
  up.set(ActionType::PRESS, [this] { this->handleUp(); });
  Action down;
  down.set(ActionType::PRESS, [this] { this->handleDown(); });
  Action left;
  left.set(ActionType::PRESS, [this] { this->handleLeft(); });
  Action right;
  right.set(ActionType::PRESS, [this] { this->handleRight(); });
  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->handleConfirm(); });
  Action cancel;
  cancel.set(ActionType::PRESS, [this] { this->handleCancel(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_UP, up);
  mapping.bind(KeyCode::KEY_DOWN, down);
  mapping.bind(KeyCode::KEY_LEFT, left);
  mapping.bind(KeyCode::KEY_RIGHT, right);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ESCAPE, cancel);
  mapping.bind(KeyCode::KEY_X, cancel);
  return true;
}

void FileSelectLayer::onEnter() {
  this->state = State::Entering;
  this->stateTime = 0.0f;
  this->time = 0.0f;
  this->inputDelay = 0.0f;
  this->slotIndex = 0;
  this->slotSelected = false;
  this->overlay = Overlay::None;
  this->startingGame = false;
  this->buttonIndex = 0;
  this->deleteIndex = 1;
  this->deletingEase = 0.0f;
  this->failedDeleteEase = 0.0f;
  this->failedDeleteTimer = 0.0f;
  this->screenFlash = 0.0f;
  this->selectionFlashTime = 0.0f;
  this->selectionFlashAlternate = false;
  this->buttons.clear();
  this->leaveHandler = nullptr;

  for (SlotVisual &visual : this->visuals)
    visual = SlotVisual{};

  if (this->hasSlots) {
    for (int i = 0; i < SLOT_COUNT; i++) {
      SlotVisual &visual = this->visuals[i];
      visual.visible = true;
      visual.x = CENTER_X + SCREEN_WIDTH;
      visual.y = idleY(i);
      visual.highlightDelay = HIGHLIGHT_DELAY;
      this->moveSlot(i, CENTER_X, idleY(i),
                     static_cast<float>(i) * SLOT_SHOW_STAGGER);
    }
  } else {
    SlotVisual &visual = this->visuals[0];
    visual.visible = true;
    visual.x = CENTER_X + SCREEN_WIDTH;
    visual.y = SELECTED_Y;
    this->selectSlot(true);
  }

  this->playSound(WHOOSH_IN_SOUND_PATH);
}

void FileSelectLayer::update(double dt) {
  const float seconds = static_cast<float>(dt);
  this->time += seconds;

  this->nameEntry.update(seconds);
  this->assistPanel.update(seconds);
  this->updateVisuals(seconds);
  this->updateAnimation(seconds);

  if (this->inputDelay > 0.0f)
    this->inputDelay = std::max(0.0f, this->inputDelay - seconds);

  this->selectionFlashTime += seconds;
  while (this->selectionFlashTime >= SELECTION_FLASH_INTERVAL) {
    this->selectionFlashTime -= SELECTION_FLASH_INTERVAL;
    this->selectionFlashAlternate = !this->selectionFlashAlternate;
  }

  if (this->state == State::Entering) {
    this->stateTime += seconds;
    if (this->stateTime >= ENTER_DURATION)
      this->state = State::Idle;
  } else if (this->state == State::Leaving) {
    this->stateTime += seconds;
    if (this->stateTime >= ENTER_DURATION) {
      this->state = State::Idle;
      auto handler = std::move(this->leaveHandler);
      if (handler != nullptr)
        handler();
    }
  }

  this->wiggler.update(seconds);
}

bool FileSelectLayer::canAcceptInput() const {
  if (this->state != State::Idle || this->startingGame ||
      this->inputDelay > 0.0f)
    return false;
  if (this->overlay != Overlay::None)
    return true;
  if (!this->slotSelected)
    return true;
  return !this->isSlotAnimating(this->slotIndex);
}

bool FileSelectLayer::isSlotAnimating(int index) const {
  const SlotVisual &visual = this->visuals[index];
  return visual.moveDelay > 0.0f || visual.moveElapsed < visual.moveDuration ||
         visual.selectedElapsed < visual.selectedDuration;
}

void FileSelectLayer::handleUp() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == Overlay::Delete) {
    if (this->deleteIndex > 0) {
      this->deleteIndex--;
      this->wiggler.start();
      this->playSound(ROLL_UP_SOUND_PATH);
    }
    return;
  }

  if (this->overlay == Overlay::Rename) {
    this->nameEntry.handleUp();
    this->playSound(ROLL_UP_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Assist) {
    this->assistPanel.handleUp();
    this->playSound(ROLL_UP_SOUND_PATH);
    return;
  }

  if (!this->slotSelected) {
    if (this->slotIndex > 0) {
      this->slotIndex--;
      this->playSound(ROLL_UP_SOUND_PATH);
    }
    return;
  }

  if (this->buttonIndex > 0) {
    this->buttonIndex--;
    this->wiggler.start();
    this->playSound(ROLL_UP_SOUND_PATH);
  }
}

void FileSelectLayer::handleDown() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == Overlay::Delete) {
    if (this->deleteIndex < 1) {
      this->deleteIndex++;
      this->wiggler.start();
      this->playSound(ROLL_DOWN_SOUND_PATH);
    }
    return;
  }

  if (this->overlay == Overlay::Rename) {
    this->nameEntry.handleDown();
    this->playSound(ROLL_DOWN_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Assist) {
    this->assistPanel.handleDown();
    this->playSound(ROLL_DOWN_SOUND_PATH);
    return;
  }

  if (!this->slotSelected) {
    if (this->slotIndex < SLOT_COUNT - 1) {
      this->slotIndex++;
      this->playSound(ROLL_DOWN_SOUND_PATH);
    }
    return;
  }

  if (this->buttonIndex < static_cast<int>(this->buttons.size()) - 1) {
    this->buttonIndex++;
    this->wiggler.start();
    this->playSound(ROLL_DOWN_SOUND_PATH);
  }
}

void FileSelectLayer::handleLeft() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == Overlay::Rename) {
    this->nameEntry.handleLeft();
    this->playSound(ROLL_UP_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Assist) {
    this->assistPanel.handleLeft();
    this->playSound(ROLL_UP_SOUND_PATH);
  }
}

void FileSelectLayer::handleRight() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == Overlay::Rename) {
    this->nameEntry.handleRight();
    this->playSound(ROLL_DOWN_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Assist) {
    this->assistPanel.handleRight();
    this->playSound(ROLL_DOWN_SOUND_PATH);
  }
}

void FileSelectLayer::handleConfirm() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == Overlay::Delete) {
    this->confirmDelete();
    return;
  }

  if (this->overlay == Overlay::Rename) {
    this->nameEntry.handleConfirm();
    this->playSound(BUTTON_SELECT_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Assist) {
    this->assistPanel.handleConfirm();
    this->playSound(BUTTON_SELECT_SOUND_PATH);
    return;
  }

  if (!this->slotSelected) {
    this->playSound(BUTTON_SELECT_SOUND_PATH);
    this->playSound(WHOOSH_OUT_SOUND_PATH);
    this->selectSlot(true);
    return;
  }

  if (this->buttonIndex < 0 ||
      this->buttonIndex >= static_cast<int>(this->buttons.size()))
    return;

  this->activateButton(this->buttons[this->buttonIndex].action);
}

void FileSelectLayer::handleCancel() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == Overlay::Delete) {
    this->overlay = Overlay::None;
    this->inputDelay = INPUT_DELAY;
    this->wiggler.start();
    this->playSound(BUTTON_BACK_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Rename) {
    this->nameEntry.handleCancel();
    this->playSound(BUTTON_BACK_SOUND_PATH);
    return;
  }

  if (this->overlay == Overlay::Assist) {
    this->assistPanel.handleCancel();
    this->playSound(BUTTON_BACK_SOUND_PATH);
    return;
  }

  if (!this->slotSelected) {
    this->playSound(BUTTON_BACK_SOUND_PATH);
    this->returnToMenu();
    return;
  }

  if (this->hasSlots) {
    this->playSound(WHOOSH_OUT_SOUND_PATH);
    this->playSound(BUTTON_BACK_SOUND_PATH);
    this->unselectSlot();
    return;
  }

  this->playSound(BUTTON_BACK_SOUND_PATH);
  this->returnToMenu();
}

void FileSelectLayer::moveSlot(int index, float x, float y, float delay) {
  SlotVisual &visual = this->visuals[index];
  visual.fromX = visual.x;
  visual.fromY = visual.y;
  visual.toX = x;
  visual.toY = y;
  visual.moveElapsed = 0.0f;
  visual.moveDuration = SLOT_MOVE_DURATION;
  visual.moveDelay = delay;
}

void FileSelectLayer::animateSelected(int index, float target) {
  SlotVisual &visual = this->visuals[index];
  visual.selectedFrom = visual.selectedEase;
  visual.selectedTo = target;
  visual.selectedElapsed = 0.0f;
  visual.selectedDuration = SLOT_MOVE_DURATION;
}

void FileSelectLayer::selectSlot(bool resetButton) {
  if (resetButton)
    this->buttonIndex = 0;

  this->slotSelected = true;
  this->overlay = Overlay::None;
  this->inputDelay = INPUT_DELAY;
  this->wiggler.start();
  this->rebuildButtons();

  SlotVisual &selected = this->visuals[this->slotIndex];
  selected.highlightDelay = HIGHLIGHT_DELAY;
  this->moveSlot(this->slotIndex, CENTER_X, SELECTED_Y);
  this->animateSelected(this->slotIndex, 1.0f);

  for (int i = 0; i < SLOT_COUNT; i++) {
    if (i == this->slotIndex || !this->visuals[i].visible)
      continue;

    SlotVisual &other = this->visuals[i];
    const float direction = i < this->slotIndex ? -1.0f : 1.0f;
    this->moveSlot(i, other.x, other.y + direction * SCREEN_HEIGHT);
  }
}

void FileSelectLayer::unselectSlot() {
  this->slotSelected = false;
  this->overlay = Overlay::None;
  this->buttonIndex = 0;

  this->moveSlot(this->slotIndex, CENTER_X, idleY(this->slotIndex));
  this->animateSelected(this->slotIndex, 0.0f);

  for (int i = 0; i < SLOT_COUNT; i++) {
    if (i == this->slotIndex)
      continue;

    SlotVisual &other = this->visuals[i];
    other.visible = true;
    other.highlightEase = 0.0f;
    other.highlightDelay = HIGHLIGHT_DELAY;
    other.selectedEase = 0.0f;
    this->moveSlot(i, CENTER_X, idleY(i));
  }
}

void FileSelectLayer::rebuildButtons() {
  const FileSelectSlot &slot = this->slots[this->slotIndex];
  this->buttons.clear();

  if (slot.status == FileSelectSlot::Status::Ready)
    this->buttons.push_back({SlotAction::Continue, "继续", 1.0f});

  if (slot.status == FileSelectSlot::Status::Empty) {
    this->buttons.push_back({SlotAction::NewGame, "开始", 1.0f});
    this->buttons.push_back({SlotAction::Rename, "改名", SMALL_BUTTON_SCALE});
  }

  if (slot.status != FileSelectSlot::Status::Corrupted) {
    this->buttons.push_back({SlotAction::Assist,
                             slot.assistMode ? "辅助模式：开" : "辅助模式：关",
                             SMALL_BUTTON_SCALE});
    if (this->isVariantUnlocked())
      this->buttons.push_back(
          {SlotAction::Variant,
           slot.variantMode ? "变体模式：开" : "变体模式：关",
           SMALL_BUTTON_SCALE});
  }

  if (slot.status != FileSelectSlot::Status::Empty)
    this->buttons.push_back({SlotAction::Delete, "删除", SMALL_BUTTON_SCALE});

  if (this->buttons.empty())
    this->buttonIndex = 0;
  else
    this->buttonIndex = std::clamp(this->buttonIndex, 0,
                                   static_cast<int>(this->buttons.size()) - 1);
}

void FileSelectLayer::activateButton(SlotAction action) {
  switch (action) {
  case SlotAction::Continue:
  case SlotAction::NewGame:
    this->startSelectedSlot();
    return;
  case SlotAction::Rename:
    this->startRenaming();
    return;
  case SlotAction::Assist:
    this->startAssistMode();
    return;
  case SlotAction::Variant:
    this->toggleVariant();
    return;
  case SlotAction::Delete:
    this->startDeleting();
    return;
  }
}

void FileSelectLayer::startSelectedSlot() {
  this->startingGame = true;
  this->playSound(START_SOUND_PATH);
  if (this->callbacks.startHandler == nullptr ||
      !this->callbacks.startHandler(this->slotIndex,
                                    this->slots[this->slotIndex]))
    this->startingGame = false;
}

void FileSelectLayer::startRenaming() {
  const std::string initialName = this->slots[this->slotIndex].playerName;
  this->overlay = Overlay::Rename;
  this->inputDelay = INPUT_DELAY;
  this->playSound(BUTTON_SELECT_SOUND_PATH);
  this->nameEntry.open(
      initialName,
      [this](const std::string &name) {
        this->slots[this->slotIndex].playerName = name;
        this->overlay = Overlay::None;
        this->inputDelay = INPUT_DELAY;
      },
      [this] {
        this->overlay = Overlay::None;
        this->inputDelay = INPUT_DELAY;
      });
}

void FileSelectLayer::startAssistMode() {
  this->overlay = Overlay::Assist;
  this->inputDelay = INPUT_DELAY;
  this->playSound(BUTTON_SELECT_SOUND_PATH);
  this->assistPanel.open(this->slots[this->slotIndex].assistMode,
                         [this](std::optional<bool> enabled) {
                           if (enabled.has_value()) {
                             FileSelectSlot &slot =
                                 this->slots[this->slotIndex];
                             slot.assistMode = *enabled;
                             if (slot.assistMode)
                               slot.variantMode = false;
                             this->rebuildButtons();
                           }

                           this->overlay = Overlay::None;
                           this->inputDelay = INPUT_DELAY;
                         });
}

void FileSelectLayer::toggleVariant() {
  if (!this->isVariantUnlocked())
    return;

  FileSelectSlot &slot = this->slots[this->slotIndex];
  slot.variantMode = !slot.variantMode;
  if (slot.variantMode)
    slot.assistMode = false;

  this->playSound(slot.variantMode ? TOGGLE_ON_SOUND_PATH
                                   : TOGGLE_OFF_SOUND_PATH);
  this->wiggler.start();
  this->rebuildButtons();
}

void FileSelectLayer::startDeleting() {
  this->overlay = Overlay::Delete;
  this->deleteIndex = 1;
  this->wiggler.start();
  this->playSound(DELETE_PROMPT_SOUND_PATH);
}

void FileSelectLayer::confirmDelete() {
  if (this->deleteIndex == 1) {
    this->overlay = Overlay::None;
    this->inputDelay = INPUT_DELAY;
    this->wiggler.start();
    this->playSound(BUTTON_BACK_SOUND_PATH);
    return;
  }

  if (this->callbacks.deleteHandler == nullptr ||
      !this->callbacks.deleteHandler(this->slotIndex)) {
    this->failedDeleteTimer = DELETE_FAILED_DURATION;
    this->playSound(DELETE_FAILED_SOUND_PATH);
    return;
  }

  if (this->callbacks.loadSlot != nullptr)
    this->slots[this->slotIndex] = this->callbacks.loadSlot(this->slotIndex);
  else
    this->slots[this->slotIndex] = FileSelectSlot{};

  this->hasSlots = false;
  for (const FileSelectSlot &slot : this->slots) {
    if (slot.status != FileSelectSlot::Status::Empty) {
      this->hasSlots = true;
      break;
    }
  }

  this->overlay = Overlay::None;
  this->inputDelay = INPUT_DELAY;
  this->deletingEase = 0.0f;
  this->screenFlash = 1.0f;
  this->rebuildButtons();
  this->unselectSlot();
  this->playSound(DELETE_DONE_SOUND_PATH);
}

void FileSelectLayer::leave(LeaveDirection direction,
                            std::function<void()> onFinished) {
  if (this->state != State::Idle)
    return;

  this->state = State::Leaving;
  this->stateTime = 0.0f;
  this->leaveHandler = std::move(onFinished);
  this->playSound(WHOOSH_OUT_SOUND_PATH);

  const float hiddenX = CENTER_X + (direction == LeaveDirection::Left
                                        ? -SCREEN_WIDTH
                                        : SCREEN_WIDTH);
  for (int i = 0; i < SLOT_COUNT; i++) {
    SlotVisual &visual = this->visuals[i];
    if (!visual.visible)
      continue;

    const bool selected = this->slotSelected && i == this->slotIndex;
    this->moveSlot(i, hiddenX, selected ? CENTER_Y : visual.y,
                   static_cast<float>(i) * SLOT_SHOW_STAGGER);
  }
}

void FileSelectLayer::returnToMenu() {
  this->leave(LeaveDirection::Right, this->callbacks.cancelHandler);
}

void FileSelectLayer::updateVisuals(float dt) {
  for (int i = 0; i < SLOT_COUNT; i++) {
    SlotVisual &visual = this->visuals[i];

    if (visual.moveDelay > 0.0f) {
      visual.moveDelay -= dt;
    } else if (visual.moveElapsed < visual.moveDuration) {
      visual.moveElapsed =
          std::min(visual.moveDuration, visual.moveElapsed + dt);
      const float progress =
          Easing::cubicInOut(visual.moveElapsed / visual.moveDuration);
      visual.x = visual.fromX + (visual.toX - visual.fromX) * progress;
      visual.y = visual.fromY + (visual.toY - visual.fromY) * progress;
    }

    if (visual.selectedElapsed < visual.selectedDuration) {
      visual.selectedElapsed =
          std::min(visual.selectedDuration, visual.selectedElapsed + dt);
      const float progress =
          Easing::cubicInOut(visual.selectedElapsed / visual.selectedDuration);
      visual.selectedEase =
          visual.selectedFrom +
          (visual.selectedTo - visual.selectedFrom) * progress;
    }

    if (!visual.visible)
      continue;

    if (visual.highlightDelay > 0.0f) {
      visual.highlightDelay -= dt;
      continue;
    }

    const bool highlighted = i == this->slotIndex;
    const bool exists = this->slots[i].status != FileSelectSlot::Status::Empty;
    const float target =
        highlighted && (exists || !this->slotSelected) ? 1.0f : 0.0f;
    visual.highlightEase =
        approach(visual.highlightEase, target, dt * HIGHLIGHT_SPEED);
  }
}

void FileSelectLayer::updateAnimation(float dt) {
  const bool deleting = this->overlay == Overlay::Delete;
  this->deletingEase = approach(this->deletingEase, deleting ? 1.0f : 0.0f,
                                dt * CUBE_RESPONSE_SPEED);
  this->failedDeleteEase = approach(
      this->failedDeleteEase, this->failedDeleteTimer > 0.0f ? 1.0f : 0.0f,
      dt * CUBE_RESPONSE_SPEED);
  if (this->failedDeleteTimer > 0.0f)
    this->failedDeleteTimer = std::max(0.0f, this->failedDeleteTimer - dt);
  this->screenFlash =
      approach(this->screenFlash, 0.0f, dt * CUBE_RESPONSE_SPEED);
}

void FileSelectLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->buttonFont == nullptr ||
      this->cardSprite == nullptr || this->ticketSprite == nullptr)
    return;

  for (int i = 0; i < SLOT_COUNT; i++) {
    if (this->visuals[i].visible)
      this->drawSlot(canvas, i);
  }

  if (this->overlay == Overlay::Delete || this->deletingEase > 0.0f)
    this->drawDeleteConfirmation(canvas);

  if (this->overlay == Overlay::Rename)
    this->nameEntry.draw(canvas, *this->font, *this->buttonFont);

  if (this->overlay == Overlay::Assist)
    this->assistPanel.draw(canvas, *this->font, *this->buttonFont);

  if (this->screenFlash > 0.0f)
    canvas.drawRect(-10.0f, -10.0f, SCREEN_WIDTH + 20.0f, SCREEN_HEIGHT + 20.0f,
                    Color::WHITE.withAlpha(Easing::cubicOut(this->screenFlash)),
                    UI_DEPTH);
}

void FileSelectLayer::drawSlot(Canvas2D &canvas, int index) const {
  const SlotVisual &visual = this->visuals[index];
  const FileSelectSlot &slot = this->slots[index];
  const float split = Easing::cubicInOut(visual.highlightEase);

  if (index == this->slotIndex)
    this->drawButtons(canvas, visual);

  this->drawTicket(canvas, slot, visual.x + split * SPLIT_DISTANCE, visual.y);
  this->drawCard(canvas, slot, visual.x - split * SPLIT_DISTANCE, visual.y,
                 slot.status == FileSelectSlot::Status::Empty
                     ? visual.selectedEase
                     : 1.0f);
}

void FileSelectLayer::drawTicket(Canvas2D &canvas, const FileSelectSlot &slot,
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

void FileSelectLayer::drawCard(Canvas2D &canvas, const FileSelectSlot &slot,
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

void FileSelectLayer::drawPortrait(Canvas2D &canvas, float centerX,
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

void FileSelectLayer::drawButtons(Canvas2D &canvas,
                                  const SlotVisual &visual) const {
  if (visual.selectedEase <= 0.0f)
    return;

  const int count = static_cast<int>(this->buttons.size());
  const float lineHeight = this->buttonFont->getLineHeight();
  const float wiggle = this->wiggler.getValue() * WIGGLE_DISTANCE;
  float y = visual.y + BUTTON_START_Y + BUTTON_SPREAD_Y * visual.selectedEase;

  for (int i = 0; i < count; i++) {
    const Button &button = this->buttons[i];
    const bool selected =
        i == this->buttonIndex && this->overlay != Overlay::Delete;
    const Color color = selected
                            ? (this->selectionFlashAlternate ? SELECTED_COLOR_B
                                                             : SELECTED_COLOR_A)
                            : Color::WHITE;
    drawTextTopCentered(canvas, *this->buttonFont, button.label,
                        visual.x + (selected ? wiggle : 0.0f), y, button.scale,
                        color);
    y += lineHeight * button.scale + BUTTON_GAP;
  }
}

void FileSelectLayer::drawDeleteConfirmation(Canvas2D &canvas) const {
  const float ease = Easing::cubicOut(this->deletingEase);
  const float lineHeight = this->buttonFont->getLineHeight();

  canvas.drawRect(-10.0f, -10.0f, SCREEN_WIDTH + 20.0f, SCREEN_HEIGHT + 20.0f,
                  TEXT_BLACK.withAlpha(DELETE_OVERLAY_ALPHA * ease), UI_DEPTH);

  drawTextBottomCentered(canvas, *this->buttonFont, "确定要删除吗？", CENTER_X,
                         CENTER_Y - 16.0f - 64.0f * (1.0f - ease), 1.0f,
                         Color::WHITE.withAlpha(ease));

  const float wiggle = this->wiggler.getValue() * WIGGLE_DISTANCE *
                       DELETE_WIGGLE_DISTANCE * ease;
  const float optionsY = CENTER_Y + 16.0f + 64.0f * (1.0f - ease);

  const bool yesSelected =
      this->overlay == Overlay::Delete && this->deleteIndex == 0;
  const bool noSelected =
      this->overlay == Overlay::Delete && this->deleteIndex == 1;
  const Color highlightColor =
      this->selectionFlashAlternate ? SELECTED_COLOR_B : SELECTED_COLOR_A;

  drawTextTopCentered(
      canvas, *this->buttonFont, "是", CENTER_X + (yesSelected ? wiggle : 0.0f),
      optionsY, BUTTON_SELECT_SCALE,
      (yesSelected ? highlightColor : DELETED_OPTION_COLOR).withAlpha(ease));
  drawTextTopCentered(
      canvas, *this->buttonFont, "否", CENTER_X + (noSelected ? wiggle : 0.0f),
      optionsY + lineHeight, BUTTON_SELECT_SCALE,
      (noSelected ? highlightColor : DELETED_OPTION_COLOR).withAlpha(ease));

  if (this->failedDeleteEase <= 0.0f)
    return;

  const bool shaking =
      this->failedDeleteEase < 1.0f && this->failedDeleteTimer > 0.0f;
  const float shakeX = shaking ? std::sin(this->time * 90.0f) * 5.0f : 0.0f;
  const float shakeY = shaking ? std::cos(this->time * 70.0f) * 5.0f : 0.0f;
  const float failureScale = 0.8f + 0.2f * (1.0f - this->failedDeleteEase);

  drawTextTopCentered(
      canvas, *this->buttonFont, "删除失败", CENTER_X + shakeX,
      CENTER_Y + 440.0f - 100.0f * ease + shakeY, failureScale,
      DELETE_FAILED_COLOR.withAlpha(this->failedDeleteEase * ease));
}

} // namespace celeste::game
