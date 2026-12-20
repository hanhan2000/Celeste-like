#include "game/dialogue/dialogue_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/asset/bitmap_font.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene_layer_context.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;

namespace {

constexpr float BOX_MARGIN = 10.0f;
constexpr float BOX_HEIGHT = 46.0f;
constexpr float TEXT_PADDING = 8.0f;
constexpr float TEXT_LINE_HEIGHT = 14.0f;
constexpr int TEXT_DEPTH = 0;
const Color BOX_COLOR = Color::fromHex(0x000000, 0.75f);

std::size_t utf8Length(unsigned char first) {
  if ((first & 0x80) == 0)
    return 1;
  if ((first & 0xE0) == 0xC0)
    return 2;
  if ((first & 0xF0) == 0xE0)
    return 3;
  if ((first & 0xF8) == 0xF0)
    return 4;
  return 1;
}

std::size_t countCodepoints(const std::string &text) {
  std::size_t count = 0;
  std::size_t index = 0;
  while (index < text.size()) {
    index += utf8Length(static_cast<unsigned char>(text[index]));
    ++count;
  }
  return count;
}

std::string prefixByCodepoints(const std::string &text, std::size_t count) {
  std::size_t index = 0;
  while (index < text.size() && count > 0) {
    index += utf8Length(static_cast<unsigned char>(text[index]));
    --count;
  }
  return text.substr(0, std::min(index, text.size()));
}

} // namespace

DialogueLayer::DialogueLayer(std::vector<std::string> lines)
    : lines(std::move(lines)) {}

bool DialogueLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>("fonts/chinese.json");
  if (this->font == nullptr)
    return false;

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->confirm(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_Z, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  return true;
}

void DialogueLayer::confirm() {
  if (this->index >= this->lines.size())
    return;

  const std::size_t length = countCodepoints(this->lines[this->index]);
  if (this->visibleChars < static_cast<float>(length)) {
    this->visibleChars = static_cast<float>(length);
    return;
  }

  ++this->index;
  this->visibleChars = 0.0f;
  if (this->index < this->lines.size())
    return;

  this->done = true;
}

void DialogueLayer::update(double dt) {
  if (this->done || this->index >= this->lines.size())
    return;

  const float length =
      static_cast<float>(countCodepoints(this->lines[this->index]));
  this->visibleChars =
      std::min(length, this->visibleChars +
                           static_cast<float>(dt) * DialogueLayer::TYPE_SPEED);
}

void DialogueLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->done || this->index >= this->lines.size())
    return;

  const View2D &view = canvas.getView();
  const float x = BOX_MARGIN;
  const float width = view.size.getX() - BOX_MARGIN * 2.0f;
  const float y = view.size.getY() - BOX_MARGIN - BOX_HEIGHT;

  canvas.drawRect(x, y, width, BOX_HEIGHT, BOX_COLOR, TEXT_DEPTH);

  const std::string visible = prefixByCodepoints(
      this->lines[this->index], static_cast<std::size_t>(this->visibleChars));
  const float lineHeight = this->font->getLineHeight();
  const float scale =
      lineHeight > 0.0f ? TEXT_LINE_HEIGHT / lineHeight : 1.0f;
  canvas.push(x + TEXT_PADDING, y + TEXT_PADDING, scale, scale);
  canvas.drawString(*this->font, visible, 0.0f, 0.0f, Color::WHITE, TEXT_DEPTH);
  canvas.pop();
}

} // namespace celeste::game
