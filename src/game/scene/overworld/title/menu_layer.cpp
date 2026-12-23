#include "game/scene/overworld/title/menu_layer.h"

#include "engine/core/easing.h"
#include "engine/asset/asset_scope.h"
#include "engine/render/bitmap_font.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene_layer_context.h"
#include "game/asset/texture_atlas.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::input;
using namespace celeste::render;
using namespace celeste::scene;
using namespace celeste::game::ui;

namespace {

constexpr float MENU_START_CENTER_X = 320.0f;
constexpr float MENU_START_TOP_Y = 160.0f;
constexpr float MENU_START_LABEL_GAP = 48.0f;
constexpr float MENU_START_LABEL_SCALE = 1.5f;
constexpr float MENU_START_LABEL_MAX_WIDTH = 256.0f;
constexpr float MENU_SMALL_ICON_X = 180.0f;
constexpr float MENU_SMALL_LABEL_OFFSET_X = 84.0f;
constexpr float MENU_ICON_SIZE = 64.0f;
constexpr float MENU_SMALL_HEIGHT_SCALE = 1.25f;

constexpr float SELECTION_SLIDE_DISTANCE = 32.0f;
constexpr float SELECTION_WIGGLE_HEIGHT = 8.0f;
constexpr float START_CONFIRM_BOUNCE_HEIGHT = 40.0f;
constexpr float SELECTION_EASE_SPEED = 6.0f;
constexpr float SELECTION_FLASH_INTERVAL = 0.1f;
constexpr float WIGGLE_DURATION = 0.25f;
constexpr float WIGGLE_FREQUENCY = 4.0f;
constexpr float CONFIRM_BOUNCE_DURATION = 0.4f;
constexpr float CONFIRM_BOUNCE_FREQUENCY = 2.0f;
constexpr float CONFIRM_ROTATE_DURATION = 0.3f;
constexpr float CONFIRM_ROTATE_FREQUENCY = 6.0f;
constexpr float START_CONFIRM_ROTATION_DEGREES = 10.0f;
constexpr float MENU_CONFIRM_DELAY = 0.2f;

constexpr float MENU_ENTER_DELAY = 0.1f;
constexpr float MENU_SLIDE_DURATION = 0.2f;
constexpr float MENU_ENTER_DURATION =
    MENU_ENTER_DELAY + MENU_SLIDE_DURATION;
constexpr float MENU_LEAVE_DURATION = 0.2f;
constexpr float MENU_HIDDEN_OFFSET_X = -640.0f;

constexpr int MENU_DEPTH = 0;

constexpr const char *ATLAS_PATH = "atlases/Menu/index.json";
constexpr const char *ROLL_UP_SOUND_PATH = "audio/sfx/ui/roll_up.ogg";
constexpr const char *ROLL_DOWN_SOUND_PATH = "audio/sfx/ui/roll_down.ogg";
constexpr const char *BUTTON_SELECT_SOUND_PATH =
    "audio/sfx/ui/button_select.ogg";
constexpr const char *BUTTON_CLIMB_SOUND_PATH =
    "audio/sfx/ui/button_climb.ogg";
constexpr const char *BUTTON_BACK_SOUND_PATH =
    "audio/sfx/ui/button_back.ogg";
constexpr const char *WHOOSH_LIST_IN_SOUND_PATH =
    "audio/sfx/ui/whoosh_list_in.ogg";
constexpr const char *WHOOSH_LIST_OUT_SOUND_PATH =
    "audio/sfx/ui/whoosh_list_out.ogg";

const Color SELECTED_COLOR_A = Color::fromHex(0x84FF54);
const Color SELECTED_COLOR_B = Color::fromHex(0xFCFF59);

} // namespace

MenuLayer::MenuLayer(std::function<void()> enterHandler,
                       std::function<void()> cancelHandler,
                       std::function<void(const char *)> soundHandler)
    : enterHandler(std::move(enterHandler)),
      cancelHandler(std::move(cancelHandler)),
      soundHandler(std::move(soundHandler)) {}

MenuLayer::~MenuLayer() = default;

void MenuLayer::addItem(std::string label, std::function<void()> onConfirm) {
  this->menu.addItem(std::move(label), std::move(onConfirm));
  this->animations.emplace_back();
  this->configureAnimation(this->animations.size() - 1);
}

void MenuLayer::configureAnimation(std::size_t index) {
  MenuAnimation animation;
  animation.wiggle.configure(WIGGLE_DURATION, WIGGLE_FREQUENCY);

  if (index == 0) {
    animation.bigBounce.configure(CONFIRM_BOUNCE_DURATION,
                                  CONFIRM_BOUNCE_FREQUENCY);
    animation.rotate.configure(CONFIRM_ROTATE_DURATION,
                               CONFIRM_ROTATE_FREQUENCY);
  }

  this->animations[index] = animation;
}

void MenuLayer::playSound(const char *path) const {
  if (this->soundHandler != nullptr)
    this->soundHandler(path);
}

bool MenuLayer::onLoad(SceneLayerContext &context) {
  this->atlas = context.getAssets().load<TextureAtlas>(ATLAS_PATH);
  if (this->atlas == nullptr)
    return false;

  this->icons = {
      this->atlas->get("menu/start"),
      this->atlas->get("menu/options"),
      this->atlas->get("menu/credits"),
      this->atlas->get("menu/exit"),
  };
  this->font = context.getAssets().load<BitmapFont>(
      "fonts/chinese_outline.json");
  if (this->font == nullptr)
    return false;

  Action up;
  up.set(ActionType::PRESS, [this] { this->handleUp(); });

  Action down;
  down.set(ActionType::PRESS, [this] { this->handleDown(); });

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->handleConfirm(); });

  Action cancel;
  cancel.set(ActionType::PRESS, [this] { this->handleCancel(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_UP, up);
  mapping.bind(KeyCode::KEY_DOWN, down);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ESCAPE, cancel);
  mapping.bind(KeyCode::KEY_X, cancel);
  return true;
}

void MenuLayer::onEnter() {
  this->state = State::Entering;
  this->stateTime = 0.0f;
  this->menu.resetSelection();
  this->pendingConfirm = false;
  this->confirmDelay = 0.0f;
  this->selectionFlashTime = 0.0f;
  this->selectionFlashAlternate = false;
  this->leaveHandler = nullptr;

  for (std::size_t i = 0; i < this->animations.size(); i++)
    this->configureAnimation(i);

  if (this->enterHandler != nullptr)
    this->enterHandler();

  this->playSound(WHOOSH_LIST_IN_SOUND_PATH);
}

void MenuLayer::handleUp() {
  if (this->state != State::Visible || this->pendingConfirm)
    return;
  this->moveSelection(-1);
}

void MenuLayer::handleDown() {
  if (this->state != State::Visible || this->pendingConfirm)
    return;
  this->moveSelection(1);
}

void MenuLayer::handleConfirm() {
  if (this->state != State::Visible || this->pendingConfirm)
    return;
  this->confirmSelection();
}

void MenuLayer::handleCancel() {
  if (this->state != State::Visible || this->pendingConfirm)
    return;
  this->cancel();
}

void MenuLayer::moveSelection(int direction) {
  if (this->menu.getItems().empty())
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
  this->animations[selected].wiggle.start();
}

void MenuLayer::confirmSelection() {
  if (this->menu.getItems().empty())
    return;

  const std::size_t selected = this->menu.getSelectedIndex();
  MenuAnimation &animation = this->animations[selected];

  if (selected != 0) {
    this->pendingConfirm = true;
    this->confirmDelay = MENU_CONFIRM_DELAY;
    this->playSound(BUTTON_SELECT_SOUND_PATH);
    return;
  }

  this->playSound(WHOOSH_LIST_OUT_SOUND_PATH);
  this->playSound(BUTTON_CLIMB_SOUND_PATH);
  animation.confirmed = true;
  animation.wiggle.start();
  animation.bigBounce.start();
  animation.rotate.start();
  this->state = State::Leaving;
  this->stateTime = 0.0f;
}

void MenuLayer::cancel() {
  this->playSound(WHOOSH_LIST_OUT_SOUND_PATH);
  this->playSound(BUTTON_BACK_SOUND_PATH);
  this->leaveHandler = this->cancelHandler;
  this->state = State::Leaving;
  this->stateTime = 0.0f;
}

void MenuLayer::animate(float frameDelta) {
  this->selectionFlashTime += frameDelta;
  while (this->selectionFlashTime >= SELECTION_FLASH_INTERVAL) {
    this->selectionFlashTime -= SELECTION_FLASH_INTERVAL;
    this->selectionFlashAlternate = !this->selectionFlashAlternate;
  }

  const std::size_t selected = this->menu.getSelectedIndex();
  for (std::size_t i = 0; i < this->animations.size(); i++) {
    MenuAnimation &animation = this->animations[i];
    const float target = i == selected ? 1.0f : 0.0f;
    const float step = SELECTION_EASE_SPEED * frameDelta;

    if (animation.selectionEase < target)
      animation.selectionEase =
          std::min(target, animation.selectionEase + step);
    else if (animation.selectionEase > target)
      animation.selectionEase =
          std::max(target, animation.selectionEase - step);

    animation.wiggle.update(frameDelta);
    animation.bigBounce.update(frameDelta);
    animation.rotate.update(frameDelta);
  }
}

void MenuLayer::update(double dt) {
  const float seconds = static_cast<float>(dt);

  if (this->state == State::Entering) {
    this->stateTime += seconds;
    if (this->stateTime >= MENU_ENTER_DURATION)
      this->state = State::Visible;
  } else if (this->state == State::Leaving) {
    this->stateTime += seconds;
    if (this->stateTime >= MENU_LEAVE_DURATION) {
      this->state = State::Hidden;
      if (this->leaveHandler != nullptr) {
        auto handler = std::move(this->leaveHandler);
        this->leaveHandler = nullptr;
        handler();
      } else
        this->menu.confirm();
    }
  }

  if (this->pendingConfirm) {
    this->confirmDelay -= seconds;

    if (this->confirmDelay <= 0.0f) {
      this->pendingConfirm = false;
      this->menu.confirm();
    }
  }

  this->animate(seconds);
}

void MenuLayer::draw(Canvas2D &canvas) const {
  if (this->state == State::Hidden)
    return;

  const std::vector<Menu::Item> &items = this->menu.getItems();
  BitmapFont *font = this->font;

  if (font == nullptr || items.empty() ||
      this->animations.size() < items.size())
    return;

  float offsetX = 0.0f;

  if (this->state == State::Entering) {
    const float enterTime = std::min(this->stateTime, MENU_ENTER_DURATION);
    const float slide = std::clamp(
        (enterTime - MENU_ENTER_DELAY) / MENU_SLIDE_DURATION, 0.0f, 1.0f);
    offsetX = MENU_HIDDEN_OFFSET_X * (1.0f - Easing::cubicOut(slide));
  } else if (this->state == State::Leaving) {
    const float leaveTime = std::min(this->stateTime, MENU_LEAVE_DURATION);
    offsetX = MENU_HIDDEN_OFFSET_X *
              Easing::cubicIn(leaveTime / MENU_LEAVE_DURATION);
  }

  canvas.push(offsetX, 0.0f);

  const std::size_t selected = this->menu.getSelectedIndex();
  const Color selectedColor = this->selectionFlashAlternate
                                  ? SELECTED_COLOR_B
                                  : SELECTED_COLOR_A;
  const float lineHeight = font->getLineHeight();
  const Subtexture *startIcon = this->icons[0];
  const MenuAnimation &startAnimation = this->animations[0];
  const float startBounce =
      startAnimation.wiggle.getValue() * SELECTION_WIGGLE_HEIGHT;
  const float startConfirmBounce =
      std::abs(startAnimation.bigBounce.getValue() *
               START_CONFIRM_BOUNCE_HEIGHT);
  float startIconHeight = 0.0f;

  if (startIcon != nullptr) {
    startIconHeight = startIcon->getSourceHeight();
    const float startIconY = MENU_START_TOP_Y - startConfirmBounce +
                             (startAnimation.confirmed ? 0.0f : startBounce);
    const float startRotation =
        startAnimation.rotate.getValue() * START_CONFIRM_ROTATION_DEGREES *
        0.01745329252f;
    const float startIconCenterX =
        MENU_START_CENTER_X + std::sin(startRotation) * startIconHeight * 0.5f;
    const float startIconCenterY =
        startIconY + startIconHeight -
        std::cos(startRotation) * startIconHeight * 0.5f;
    canvas.drawRotated(*startIcon, startIconCenterX, startIconCenterY,
                       startRotation, Color::WHITE, MENU_DEPTH);
  }

  const float startLabelRestCenterY =
      MENU_START_TOP_Y + startIconHeight + MENU_START_LABEL_GAP;
  const float startLabelCenterY = startLabelRestCenterY + startBounce;
  const float startLabelWidth = canvas.measureString(*font, items[0].label);
  float startLabelScale = MENU_START_LABEL_SCALE;

  if (startLabelWidth * startLabelScale > MENU_START_LABEL_MAX_WIDTH)
    startLabelScale = MENU_START_LABEL_MAX_WIDTH / startLabelWidth;

  canvas.push(MENU_START_CENTER_X - startLabelWidth * startLabelScale * 0.5f,
              startLabelCenterY - lineHeight * startLabelScale * 0.5f,
              startLabelScale, startLabelScale);
  canvas.drawString(*font, items[0].label, 0.0f, 0.0f,
                    selected == 0 ? selectedColor : Color::WHITE, MENU_DEPTH);
  canvas.pop();

  const float firstSmallPositionY = startLabelRestCenterY + lineHeight;
  const float smallStep = lineHeight * MENU_SMALL_HEIGHT_SCALE;

  for (std::size_t i = 1;
       i < items.size() && i < this->icons.size(); i++) {
    const MenuAnimation &animation = this->animations[i];
    const Color color = i == selected ? selectedColor : Color::WHITE;
    const float positionY =
        firstSmallPositionY + static_cast<float>(i - 1) * smallStep;
    const float selectionOffsetX =
        Easing::cubicInOut(animation.selectionEase) * SELECTION_SLIDE_DISTANCE;
    const float wiggleY =
        animation.wiggle.getValue() * SELECTION_WIGGLE_HEIGHT;
    const Subtexture *icon = this->icons[i];

    if (icon != nullptr) {
      const float iconScale = MENU_ICON_SIZE / icon->getSourceWidth();
      const float iconAnchorY = positionY + lineHeight * 0.5f + wiggleY;

      canvas.push(MENU_SMALL_ICON_X + selectionOffsetX,
                  iconAnchorY - icon->getSourceHeight() * 0.5f * iconScale,
                  iconScale, iconScale);
      canvas.draw(*icon, 0.0f, 0.0f, Color::WHITE, MENU_DEPTH);
      canvas.pop();
    }

    canvas.drawString(
        *font, items[i].label,
        MENU_SMALL_ICON_X + MENU_SMALL_LABEL_OFFSET_X + selectionOffsetX,
        positionY + wiggleY, color, MENU_DEPTH);
  }

  canvas.pop();
}

} // namespace celeste::game
