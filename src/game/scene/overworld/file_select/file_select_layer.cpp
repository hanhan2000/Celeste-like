#include "game/scene/overworld/file_select/file_select_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/core/easing.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene_layer_context.h"
#include "game/scene/overworld/file_select/file_select_layout.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>

namespace celeste::game {

using namespace celeste::core;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::game::file_select_layout;

namespace {

constexpr float SLOT_MOVE_DURATION = 0.25f;
constexpr float SLOT_SHOW_STAGGER = 0.02f;
constexpr float HIGHLIGHT_DELAY = 0.35f;
constexpr float HIGHLIGHT_SPEED = 4.0f;
constexpr float INPUT_DELAY = 0.1f;
constexpr float ENTER_DURATION =
    SLOT_MOVE_DURATION + SLOT_SHOW_STAGGER * (FILE_SELECT_SLOT_COUNT - 1);
constexpr float SELECTION_FLASH_INTERVAL = 0.1f;
constexpr float WIGGLE_DURATION = 0.4f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float DELETE_FAILED_DURATION = 3.0f;
constexpr float CUBE_RESPONSE_SPEED = 4.0f;
constexpr float SMALL_BUTTON_SCALE = 0.7f;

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

float approach(float value, float target, float step) {
  if (value < target)
    return std::min(target, value + step);
  if (value > target)
    return std::max(target, value - step);
  return target;
}

} // namespace

FileSelectLayer::FileSelectLayer(FileSelectCallbacks callbacks)
    : callbacks(std::move(callbacks)) {
  this->wiggler.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);
}

FileSelectLayer::~FileSelectLayer() = default;

bool FileSelectLayer::preload(asset::AssetScope &assets) {
  return FileSelectView::preload(assets);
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
  if (!this->view.load(context.getAssets()))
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
  this->overlay = FileSelectOverlay::None;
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

  for (FileSelectSlotVisual &visual : this->visuals)
    visual = FileSelectSlotVisual{};

  if (this->hasSlots) {
    for (int i = 0; i < SLOT_COUNT; i++) {
      FileSelectSlotVisual &visual = this->visuals[i];
      visual.visible = true;
      visual.x = CENTER_X + SCREEN_WIDTH;
      visual.y = idleY(i);
      visual.highlightDelay = HIGHLIGHT_DELAY;
      this->moveSlot(i, CENTER_X, idleY(i),
                     static_cast<float>(i) * SLOT_SHOW_STAGGER);
    }
  } else {
    FileSelectSlotVisual &visual = this->visuals[0];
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
  if (this->overlay != FileSelectOverlay::None)
    return true;
  if (!this->slotSelected)
    return true;
  return !this->isSlotAnimating(this->slotIndex);
}

bool FileSelectLayer::isSlotAnimating(int index) const {
  const FileSelectSlotVisual &visual = this->visuals[index];
  return visual.moveDelay > 0.0f || visual.moveElapsed < visual.moveDuration ||
         visual.selectedElapsed < visual.selectedDuration;
}

void FileSelectLayer::handleUp() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == FileSelectOverlay::Delete) {
    if (this->deleteIndex > 0) {
      this->deleteIndex--;
      this->wiggler.start();
      this->playSound(ROLL_UP_SOUND_PATH);
    }
    return;
  }

  if (this->overlay == FileSelectOverlay::Rename) {
    this->nameEntry.handleUp();
    this->playSound(ROLL_UP_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Assist) {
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

  if (this->overlay == FileSelectOverlay::Delete) {
    if (this->deleteIndex < 1) {
      this->deleteIndex++;
      this->wiggler.start();
      this->playSound(ROLL_DOWN_SOUND_PATH);
    }
    return;
  }

  if (this->overlay == FileSelectOverlay::Rename) {
    this->nameEntry.handleDown();
    this->playSound(ROLL_DOWN_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Assist) {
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

  if (this->overlay == FileSelectOverlay::Rename) {
    this->nameEntry.handleLeft();
    this->playSound(ROLL_UP_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Assist) {
    this->assistPanel.handleLeft();
    this->playSound(ROLL_UP_SOUND_PATH);
  }
}

void FileSelectLayer::handleRight() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == FileSelectOverlay::Rename) {
    this->nameEntry.handleRight();
    this->playSound(ROLL_DOWN_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Assist) {
    this->assistPanel.handleRight();
    this->playSound(ROLL_DOWN_SOUND_PATH);
  }
}

void FileSelectLayer::handleConfirm() {
  if (!this->canAcceptInput())
    return;

  if (this->overlay == FileSelectOverlay::Delete) {
    this->confirmDelete();
    return;
  }

  if (this->overlay == FileSelectOverlay::Rename) {
    this->nameEntry.handleConfirm();
    this->playSound(BUTTON_SELECT_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Assist) {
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

  if (this->overlay == FileSelectOverlay::Delete) {
    this->overlay = FileSelectOverlay::None;
    this->inputDelay = INPUT_DELAY;
    this->wiggler.start();
    this->playSound(BUTTON_BACK_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Rename) {
    this->nameEntry.handleCancel();
    this->playSound(BUTTON_BACK_SOUND_PATH);
    return;
  }

  if (this->overlay == FileSelectOverlay::Assist) {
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
  FileSelectSlotVisual &visual = this->visuals[index];
  visual.fromX = visual.x;
  visual.fromY = visual.y;
  visual.toX = x;
  visual.toY = y;
  visual.moveElapsed = 0.0f;
  visual.moveDuration = SLOT_MOVE_DURATION;
  visual.moveDelay = delay;
}

void FileSelectLayer::animateSelected(int index, float target) {
  FileSelectSlotVisual &visual = this->visuals[index];
  visual.selectedFrom = visual.selectedEase;
  visual.selectedTo = target;
  visual.selectedElapsed = 0.0f;
  visual.selectedDuration = SLOT_MOVE_DURATION;
}

void FileSelectLayer::selectSlot(bool resetButton) {
  if (resetButton)
    this->buttonIndex = 0;

  this->slotSelected = true;
  this->overlay = FileSelectOverlay::None;
  this->inputDelay = INPUT_DELAY;
  this->wiggler.start();
  this->rebuildButtons();

  FileSelectSlotVisual &selected = this->visuals[this->slotIndex];
  selected.highlightDelay = HIGHLIGHT_DELAY;
  this->moveSlot(this->slotIndex, CENTER_X, SELECTED_Y);
  this->animateSelected(this->slotIndex, 1.0f);

  for (int i = 0; i < SLOT_COUNT; i++) {
    if (i == this->slotIndex || !this->visuals[i].visible)
      continue;

    FileSelectSlotVisual &other = this->visuals[i];
    const float direction = i < this->slotIndex ? -1.0f : 1.0f;
    this->moveSlot(i, other.x, other.y + direction * SCREEN_HEIGHT);
  }
}

void FileSelectLayer::unselectSlot() {
  this->slotSelected = false;
  this->overlay = FileSelectOverlay::None;
  this->buttonIndex = 0;

  this->moveSlot(this->slotIndex, CENTER_X, idleY(this->slotIndex));
  this->animateSelected(this->slotIndex, 0.0f);

  for (int i = 0; i < SLOT_COUNT; i++) {
    if (i == this->slotIndex)
      continue;

    FileSelectSlotVisual &other = this->visuals[i];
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
    this->buttons.push_back({FileSelectSlotAction::Continue, "继续", 1.0f});

  if (slot.status == FileSelectSlot::Status::Empty) {
    this->buttons.push_back({FileSelectSlotAction::NewGame, "开始", 1.0f});
    this->buttons.push_back({FileSelectSlotAction::Rename, "改名", SMALL_BUTTON_SCALE});
  }

  if (slot.status != FileSelectSlot::Status::Corrupted) {
    this->buttons.push_back({FileSelectSlotAction::Assist,
                             slot.assistMode ? "辅助模式：开" : "辅助模式：关",
                             SMALL_BUTTON_SCALE});
    if (this->isVariantUnlocked())
      this->buttons.push_back(
          {FileSelectSlotAction::Variant,
           slot.variantMode ? "变体模式：开" : "变体模式：关",
           SMALL_BUTTON_SCALE});
  }

  if (slot.status != FileSelectSlot::Status::Empty)
    this->buttons.push_back({FileSelectSlotAction::Delete, "删除", SMALL_BUTTON_SCALE});

  if (this->buttons.empty())
    this->buttonIndex = 0;
  else
    this->buttonIndex = std::clamp(this->buttonIndex, 0,
                                   static_cast<int>(this->buttons.size()) - 1);
}

void FileSelectLayer::activateButton(FileSelectSlotAction action) {
  switch (action) {
  case FileSelectSlotAction::Continue:
  case FileSelectSlotAction::NewGame:
    this->startSelectedSlot();
    return;
  case FileSelectSlotAction::Rename:
    this->startRenaming();
    return;
  case FileSelectSlotAction::Assist:
    this->startAssistMode();
    return;
  case FileSelectSlotAction::Variant:
    this->toggleVariant();
    return;
  case FileSelectSlotAction::Delete:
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
  this->overlay = FileSelectOverlay::Rename;
  this->inputDelay = INPUT_DELAY;
  this->playSound(BUTTON_SELECT_SOUND_PATH);
  this->nameEntry.open(
      initialName,
      [this](const std::string &name) {
        this->slots[this->slotIndex].playerName = name;
        this->overlay = FileSelectOverlay::None;
        this->inputDelay = INPUT_DELAY;
      },
      [this] {
        this->overlay = FileSelectOverlay::None;
        this->inputDelay = INPUT_DELAY;
      });
}

void FileSelectLayer::startAssistMode() {
  this->overlay = FileSelectOverlay::Assist;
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

                           this->overlay = FileSelectOverlay::None;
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
  this->overlay = FileSelectOverlay::Delete;
  this->deleteIndex = 1;
  this->wiggler.start();
  this->playSound(DELETE_PROMPT_SOUND_PATH);
}

void FileSelectLayer::confirmDelete() {
  if (this->deleteIndex == 1) {
    this->overlay = FileSelectOverlay::None;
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

  this->overlay = FileSelectOverlay::None;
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
    FileSelectSlotVisual &visual = this->visuals[i];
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
    FileSelectSlotVisual &visual = this->visuals[i];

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
  const bool deleting = this->overlay == FileSelectOverlay::Delete;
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
  const FileSelectViewState state{
      this->slots,
      this->visuals,
      this->buttons,
      &this->nameEntry,
      &this->assistPanel,
      this->slotIndex,
      this->buttonIndex,
      this->deleteIndex,
      this->overlay,
      this->selectionFlashAlternate,
      this->deletingEase,
      this->failedDeleteEase,
      this->failedDeleteTimer,
      this->screenFlash,
      this->time,
      this->wiggler.getValue(),
  };
  this->view.draw(canvas, state);
}

} // namespace celeste::game
