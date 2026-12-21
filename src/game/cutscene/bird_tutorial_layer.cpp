#include "game/cutscene/bird_tutorial_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/input/mapping.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/scene/scene_layer_context.h"
#include "game/scene/ui_draw.h"

#include <algorithm>

namespace celeste::game {

using namespace celeste::input;
using namespace celeste::render;

namespace {

constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *TITLE_TEXT = "突进";
constexpr const char *CONTROLS_TEXT = "上 + 右 + X";

constexpr float CENTER_X = 960.0f;
constexpr float TOP_Y = 180.0f;
constexpr float TITLE_SCALE = 0.6f;
constexpr float CONTROLS_SCALE = 0.5f;
constexpr float HORIZONTAL_PADDING = 56.0f;
constexpr float VERTICAL_PADDING = 28.0f;

const Color BACKGROUND_COLOR = Color::fromHex(0x061526);
const Color TITLE_COLOR = Color::fromHex(0x6179e2);
const Color BORDER_COLOR = Color::WHITE;

} // namespace

bool BirdTutorialLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);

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

void BirdTutorialLayer::update(double) {
  if (this->right && this->up && this->dashPressed)
    this->confirmed = true;

  this->dashPressed = false;
}

void BirdTutorialLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr)
    return;

  const std::string title = TITLE_TEXT;
  const std::string controls = CONTROLS_TEXT;
  const float titleWidth = canvas.measureString(*this->font, title) * TITLE_SCALE;
  const float controlsWidth =
      canvas.measureString(*this->font, controls) * CONTROLS_SCALE;
  const float boxWidth =
      std::max(titleWidth, controlsWidth) + HORIZONTAL_PADDING * 2.0f;
  const float lineHeight = this->font->getLineHeight();
  const float boxHeight =
      lineHeight * (TITLE_SCALE + CONTROLS_SCALE) + VERTICAL_PADDING * 2.0f;
  const float left = CENTER_X - boxWidth * 0.5f;

  canvas.drawRect(left - 4.0f, TOP_Y - 4.0f, boxWidth + 8.0f, boxHeight + 8.0f,
                  BORDER_COLOR, UI_DEPTH);
  canvas.drawRect(left, TOP_Y, boxWidth, boxHeight, BACKGROUND_COLOR,
                  UI_DEPTH);

  const float titleCenterY =
      TOP_Y + VERTICAL_PADDING + lineHeight * TITLE_SCALE * 0.5f;
  drawTextCentered(canvas, *this->font, title, CENTER_X, titleCenterY,
                   TITLE_SCALE, TITLE_COLOR);

  const float controlsCenterY = titleCenterY + lineHeight * TITLE_SCALE * 0.5f +
                                lineHeight * CONTROLS_SCALE * 0.5f;
  drawTextCentered(canvas, *this->font, controls, CENTER_X, controlsCenterY,
                   CONTROLS_SCALE, BORDER_COLOR);
}

} // namespace celeste::game
