#include "game/cutscene/bird_tutorial_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/input/mapping.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "engine/scene/scene_layer_context.h"
#include "engine/scene/scene_layer_stack.h"
#include "game/asset/texture_atlas.h"
#include "game/scene/ui_draw.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::input;
using namespace celeste::render;

namespace {

constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *ATLAS_PATH = "atlases/Gui0/index.json";
constexpr const char *DIRECTION_ICON = "controls/directions/1x-1";
constexpr const char *DASH_ICON = "controls/keyboard/x";
constexpr const char *TITLE_TEXT = "突进";
constexpr const char *PLUS_TEXT = "+";

constexpr float SCALE_SPEED = 8.0f;
constexpr float BORDER_WIDTH = 6.0f;
constexpr float BOX_HORIZONTAL_PADDING = 64.0f;
constexpr float TEXT_PADDING = 16.0f;
constexpr float ANCHOR_GAP = 32.0f;
constexpr float BUTTON_PADDING = 8.0f;
constexpr float POINTER_BASE_WIDTH = 73.0f;
constexpr int POINTER_HEIGHT = 37;

const Color BACKGROUND_COLOR = Color::fromHex(0x061526);
const Color TITLE_COLOR = Color::fromHex(0x6179e2);
const Color BORDER_COLOR = Color::WHITE;

} // namespace

BirdTutorialLayer::BirdTutorialLayer(math::Vec2 anchor) : anchor(anchor) {}

bool BirdTutorialLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);
  this->atlas = context.getAssets().load<TextureAtlas>(ATLAS_PATH);
  if (this->atlas == nullptr)
    return false;

  this->directionIcon = this->atlas->get(DIRECTION_ICON);
  this->dashIcon = this->atlas->get(DASH_ICON);
  if (this->font == nullptr || this->directionIcon == nullptr ||
      this->dashIcon == nullptr)
    return false;

  this->layers = &context.getStack();

  Action up;
  up.set(ActionType::PRESS, [this] { this->up = true; })
      .set(ActionType::RELEASE, [this] { this->up = false; });

  Action right;
  right.set(ActionType::PRESS, [this] { this->right = true; })
      .set(ActionType::RELEASE, [this] { this->right = false; });

  Action dash;
  dash.set(ActionType::PRESS, [this] { this->dashPressed = true; });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_UP, up);
  mapping.bind(KeyCode::KEY_RIGHT, right);
  mapping.bind(KeyCode::KEY_X, dash);
  return true;
}

void BirdTutorialLayer::update(double dt) {
  const float step = static_cast<float>(dt) * SCALE_SPEED;
  if (this->closing) {
    this->scale = std::max(0.0f, this->scale - step);
    if (this->scale <= 0.0f && this->layers != nullptr)
      this->layers->remove(this);

    this->dashPressed = false;
    return;
  }

  this->scale = std::min(1.0f, this->scale + step);
  if (this->scale >= 1.0f && this->right && this->up && this->dashPressed) {
    this->confirmed = true;
    this->closing = true;
  }

  this->dashPressed = false;
}

void BirdTutorialLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->directionIcon == nullptr ||
      this->dashIcon == nullptr || this->scale <= 0.0f)
    return;

  const float lineHeight = this->font->getLineHeight();
  const float titleWidth = canvas.measureString(*this->font, TITLE_TEXT);
  const float plusWidth = canvas.measureString(*this->font, PLUS_TEXT);
  const float controlsWidth =
      this->directionIcon->getSourceWidth() + BUTTON_PADDING * 2.0f +
      plusWidth + this->dashIcon->getSourceWidth() + BUTTON_PADDING * 2.0f;
  const float boxWidth =
      (std::max(titleWidth, controlsWidth) + BOX_HORIZONTAL_PADDING) *
      this->scale;
  const float boxHeight = lineHeight * 2.0f + TEXT_PADDING * 2.0f;
  const float centerX = this->anchor.getX();
  const float boxTop = this->anchor.getY() - boxHeight - ANCHOR_GAP;
  const float boxLeft = centerX - boxWidth * 0.5f;
  const float boxBottom = boxTop + boxHeight;

  canvas.drawRect(boxLeft - BORDER_WIDTH, boxTop - BORDER_WIDTH,
                  boxWidth + BORDER_WIDTH * 2.0f,
                  boxHeight + BORDER_WIDTH * 2.0f, BORDER_COLOR, UI_DEPTH);
  canvas.drawRect(boxLeft, boxTop, boxWidth, boxHeight, BACKGROUND_COLOR,
                  UI_DEPTH);

  for (int i = 0; i < POINTER_HEIGHT; i++) {
    const float rowWidth =
        (POINTER_BASE_WIDTH - static_cast<float>(i) * 2.0f) * this->scale;
    const float rowLeft = centerX - rowWidth * 0.5f;
    canvas.drawRect(rowLeft, boxBottom + static_cast<float>(i), rowWidth, 1.0f,
                    BORDER_COLOR, UI_DEPTH);
    if (rowWidth > BORDER_WIDTH * 2.0f) {
      canvas.drawRect(rowLeft + BORDER_WIDTH, boxBottom + static_cast<float>(i),
                      rowWidth - BORDER_WIDTH * 2.0f, 1.0f,
                      BACKGROUND_COLOR, UI_DEPTH);
    }
  }

  if (boxWidth <= 3.0f)
    return;

  const float titleTop = boxTop + TEXT_PADDING;
  canvas.push(centerX - titleWidth * this->scale * 0.5f, titleTop, this->scale,
              1.0f);
  canvas.drawString(*this->font, TITLE_TEXT, 0.0f, 0.0f, TITLE_COLOR, UI_DEPTH);
  canvas.pop();

  const float controlsCenterY =
      titleTop + lineHeight + lineHeight * 0.5f;
  float cursor = centerX - controlsWidth * this->scale * 0.5f;
  const float plusTop = controlsCenterY - lineHeight * 0.5f;

  cursor += BUTTON_PADDING * this->scale;
  canvas.push(cursor,
              controlsCenterY - this->directionIcon->getSourceHeight() * 0.5f,
              this->scale, 1.0f);
  canvas.draw(*this->directionIcon, 0.0f, 0.0f, Color::WHITE, UI_DEPTH);
  canvas.pop();
  cursor +=
      (this->directionIcon->getSourceWidth() + BUTTON_PADDING) * this->scale;

  canvas.push(cursor, plusTop + 2.0f, this->scale, 1.0f);
  canvas.drawString(*this->font, PLUS_TEXT, 0.0f, 0.0f, TITLE_COLOR, UI_DEPTH);
  canvas.pop();
  canvas.push(cursor, plusTop - 2.0f, this->scale, 1.0f);
  canvas.drawString(*this->font, PLUS_TEXT, 0.0f, 0.0f, Color::WHITE, UI_DEPTH);
  canvas.pop();
  cursor += plusWidth * this->scale;

  cursor += BUTTON_PADDING * this->scale;
  canvas.push(cursor, controlsCenterY - this->dashIcon->getSourceHeight() * 0.5f,
              this->scale, 1.0f);
  canvas.draw(*this->dashIcon, 0.0f, 0.0f, Color::WHITE, UI_DEPTH);
  canvas.pop();
}

} // namespace celeste::game
