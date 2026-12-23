#include "game/scene/overworld/chapter_select/chapter_select_layer.h"

#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene_layer_context.h"
#include "game/scene/overworld/chapter_select/chapter_select_layout.h"

#include <algorithm>
#include <utility>

namespace celeste::game {

using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::game::chapter_select_layout;

namespace {

constexpr float INPUT_DELAY = 0.15f;

// 原版 world_map 专用音效尚未导出，先复用现有 UI 音效
constexpr const char *ROLL_LEFT_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_RIGHT_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *SELECT_SOUND_PATH = "audio/sfx/ui/button_select.ogg";
constexpr const char *START_SOUND_PATH = "audio/sfx/ui/button_climb.ogg";
constexpr const char *BACK_SOUND_PATH = "audio/sfx/ui/button_back.ogg";

float approach(float value, float target, float maxDelta) {
  if (value < target)
    return std::min(target, value + maxDelta);
  if (value > target)
    return std::max(target, value - maxDelta);
  return target;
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

bool ChapterSelectLayer::onLoad(SceneLayerContext &context) {
  if (!this->view.load(context.getAssets()))
    return false;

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
    this->icons[i].x =
        iconIdleX(static_cast<int>(i), this->selectedIndex);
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
    this->icons[i].x =
        iconIdleX(static_cast<int>(i), this->selectedIndex);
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

  for (ChapterSelectIconVisual &icon : this->icons)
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
    ChapterSelectIconVisual &icon = this->icons[i];
    float targetX = iconIdleX(static_cast<int>(i), this->selectedIndex);
    float targetY = iconIdleY(static_cast<int>(i), this->selectedIndex);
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
          (iconIdleY(static_cast<int>(i), this->selectedIndex) -
           ICON_HIDDEN_Y) *
              enterProgress;
    } else {
      icon.y = approach(icon.y, targetY, delta * ICON_MOVE_SPEED);
    }
    icon.sizeEase = approach(
        icon.sizeEase, static_cast<int>(i) == this->selectedIndex ? 1.0f : 0.0f,
        delta * ICON_SIZE_EASE_SPEED);
  }
}

void ChapterSelectLayer::draw(Canvas2D &canvas) const {
  this->view.draw(
      canvas,
      ChapterSelectViewState{
          this->chapters,
          this->icons,
          this->unlocked,
          this->callbacks,
          this->selectedIndex,
          this->showingPanel,
          this->leaving,
          this->exitIcons,
          this->markerHidden,
          this->panelEase,
          this->flipEase,
          this->scarfEase,
          this->time,
          this->markerTime,
          this->newWiggleTimer,
          this->shakeTime,
          this->enterTime,
          this->leaveTime,
      });
}

} // namespace celeste::game
