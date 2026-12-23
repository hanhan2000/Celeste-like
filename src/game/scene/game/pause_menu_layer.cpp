#include "game/scene/game/pause_menu_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene_layer_context.h"
#include "engine/scene/scene_layer_stack.h"

#include <algorithm>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::game::ui;

namespace {

constexpr const char *FONT_PATH = "fonts/chinese_outline.json";
constexpr const char *TITLE = "暂停";
constexpr const char *PAUSE_SOUND_PATH = "audio/sfx/ui/pause.ogg";
constexpr const char *UNPAUSE_SOUND_PATH = "audio/sfx/ui/unpause.ogg";
constexpr const char *ROLL_UP_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_DOWN_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *BUTTON_SELECT_SOUND_PATH =
    "audio/sfx/ui/button_select.ogg";

constexpr float OVERLAY_ALPHA = 0.7f;
constexpr float BACKGROUND_FADE_SPEED = 8.0f;
constexpr float FLASH_INTERVAL = 0.1f;
constexpr float ITEM_SPACING = 4.0f;
constexpr float TITLE_SCALE = 2.0f;
constexpr float BUTTON_SCALE = 1.0f;
constexpr float SELECTION_WIGGLE_HEIGHT = 8.0f;
constexpr float SELECTION_WIGGLE_DURATION = 0.25f;
constexpr float SELECTION_WIGGLE_FREQUENCY = 3.0f;

const Color TITLE_COLOR = Color::fromHex(0xB0B0B0);
const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);

float approach(float value, float target, float maxDelta) {
  if (value < target)
    return std::min(target, value + maxDelta);
  if (value > target)
    return std::max(target, value - maxDelta);
  return target;
}

} // namespace

PauseMenuLayer::PauseMenuLayer(ActionHandler onAction, SoundHandler onSound)
    : onAction(std::move(onAction)), onSound(std::move(onSound)) {
  this->setProcessMode(ProcessMode::Always);
}

void PauseMenuLayer::playSound(const char *path) const {
  if (this->onSound != nullptr)
    this->onSound(path);
}

bool PauseMenuLayer::onLoad(SceneLayerContext &context) {
  this->stack = &context.getStack();
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);
  if (this->font == nullptr)
    return false;

  this->menu.addItem("继续", [this] { this->close(PauseAction::Resume); });
  this->menu.addItem("重试", [this] { this->close(PauseAction::Retry); });
  this->menu.addItem("返回地图",
                     [this] { this->close(PauseAction::ReturnToMap); });

  this->wigglers.resize(this->menu.getItems().size());
  for (animation::Wiggler &wiggler : this->wigglers)
    wiggler.configure(SELECTION_WIGGLE_DURATION, SELECTION_WIGGLE_FREQUENCY);

  Action up;
  up.set(ActionType::PRESS, [this] { this->moveSelection(-1); });

  Action down;
  down.set(ActionType::PRESS, [this] { this->moveSelection(1); });

  Action confirm;
  confirm.set(ActionType::PRESS, [this] {
    if (this->state != State::Visible || this->finished)
      return;
    this->menu.confirm();
  });

  Action cancel;
  cancel.set(ActionType::PRESS, [this] {
    if (this->state != State::Visible || this->finished)
      return;
    this->close(PauseAction::Resume);
  });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_UP, up);
  mapping.bind(KeyCode::KEY_DOWN, down);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ESCAPE, cancel);
  mapping.bind(KeyCode::KEY_X, cancel);
  return true;
}

void PauseMenuLayer::onEnter() {
  this->state = State::Visible;
  this->backgroundFade = 0.0f;
  this->flashTime = 0.0f;
  this->flashAlternate = false;
  this->finished = false;
  this->menu.resetSelection();
  this->playSound(PAUSE_SOUND_PATH);
}

void PauseMenuLayer::moveSelection(int direction) {
  if (this->state != State::Visible || this->finished)
    return;

  const std::size_t previous = this->menu.getSelectedIndex();
  if (direction < 0)
    this->menu.moveUp();
  else
    this->menu.moveDown();

  const std::size_t selected = this->menu.getSelectedIndex();
  if (selected == previous)
    return;

  this->playSound(direction < 0 ? ROLL_UP_SOUND_PATH : ROLL_DOWN_SOUND_PATH);
  if (selected < this->wigglers.size())
    this->wigglers[selected].start();
}

void PauseMenuLayer::close(PauseAction action) {
  if (this->state != State::Visible || this->finished)
    return;

  this->pendingAction = action;
  this->state = State::Leaving;
  this->playSound(action == PauseAction::Resume ? UNPAUSE_SOUND_PATH
                                                : BUTTON_SELECT_SOUND_PATH);
}

void PauseMenuLayer::update(double dt) {
  const float seconds = static_cast<float>(dt);
  const float target = this->state == State::Visible ? 1.0f : 0.0f;
  this->backgroundFade =
      approach(this->backgroundFade, target, BACKGROUND_FADE_SPEED * seconds);

  this->flashTime += seconds;
  while (this->flashTime >= FLASH_INTERVAL) {
    this->flashTime -= FLASH_INTERVAL;
    this->flashAlternate = !this->flashAlternate;
  }

  for (animation::Wiggler &wiggler : this->wigglers)
    wiggler.update(seconds);

  if (this->state != State::Leaving || this->finished)
    return;
  if (this->backgroundFade > 0.0f)
    return;

  this->finished = true;
  if (this->stack != nullptr)
    this->stack->pop();

  ActionHandler handler = std::move(this->onAction);
  if (handler != nullptr)
    handler(this->pendingAction);
}

void PauseMenuLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->backgroundFade <= 0.0f)
    return;

  const View2D &view = canvas.getView();
  const float viewWidth = view.size.getX();
  const float viewHeight = view.size.getY();

  canvas.drawRect(
      0.0f, 0.0f, viewWidth, viewHeight,
      Color::fromHex(0x000000, OVERLAY_ALPHA * this->backgroundFade), 0);

  if (this->state != State::Visible)
    return;

  const std::vector<Menu::Item> &items = this->menu.getItems();
  if (items.empty())
    return;

  const float lineHeight = this->font->getLineHeight();
  const float titleHeight = lineHeight * TITLE_SCALE;
  const float buttonHeight = lineHeight * BUTTON_SCALE;
  const float totalHeight = titleHeight + static_cast<float>(items.size()) *
                                              (buttonHeight + ITEM_SPACING);
  float cursorY = (viewHeight - totalHeight) * 0.5f;

  const float titleWidth = canvas.measureString(*this->font, TITLE);
  canvas.push((viewWidth - titleWidth * TITLE_SCALE) * 0.5f, cursorY,
              TITLE_SCALE, TITLE_SCALE);
  canvas.drawString(*this->font, TITLE, 0.0f, 0.0f, TITLE_COLOR, 0);
  canvas.pop();
  cursorY += titleHeight + ITEM_SPACING;

  const Color selectedColor =
      this->flashAlternate ? SELECTED_COLOR_B : SELECTED_COLOR_A;
  const std::size_t selected = this->menu.getSelectedIndex();

  for (std::size_t i = 0; i < items.size(); ++i) {
    const float labelWidth = canvas.measureString(*this->font, items[i].label);
    const float wiggle =
        i < this->wigglers.size()
            ? this->wigglers[i].getValue() * SELECTION_WIGGLE_HEIGHT
            : 0.0f;

    canvas.push((viewWidth - labelWidth * BUTTON_SCALE) * 0.5f,
                cursorY + wiggle, BUTTON_SCALE, BUTTON_SCALE);
    canvas.drawString(*this->font, items[i].label, 0.0f, 0.0f,
                      i == selected ? selectedColor : Color::WHITE, 0);
    canvas.pop();
    cursorY += buttonHeight + ITEM_SPACING;
  }
}

} // namespace celeste::game
