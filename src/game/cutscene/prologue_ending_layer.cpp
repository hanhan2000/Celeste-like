#include "game/cutscene/prologue_ending_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/scene/scene_layer_context.h"
#include "game/asset/dialogue_asset.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <variant>

namespace celeste::game {

using namespace celeste::render;

namespace {

constexpr const char *FONT_PATH = "fonts/chinese.json";
constexpr const char *DIALOGUE_PATH = "dialogue/prologue.json";
constexpr const char *DIALOGUE_KEY = "CH0_END";

constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr float TEXT_DELAY = 4.0f;
constexpr float TEXT_CHAR_FADE_SPEED = 20.0f;
constexpr float TEXT_START_OFFSET_Y = 1080.0f;

std::uint32_t decodeUtf8(const std::string &text, std::size_t &index) {
  const unsigned char first = static_cast<unsigned char>(text[index++]);
  if (first < 0x80)
    return first;

  int continuation = 0;
  std::uint32_t codepoint = 0;
  if ((first & 0xE0) == 0xC0) {
    continuation = 1;
    codepoint = first & 0x1F;
  } else if ((first & 0xF0) == 0xE0) {
    continuation = 2;
    codepoint = first & 0x0F;
  } else if ((first & 0xF8) == 0xF0) {
    continuation = 3;
    codepoint = first & 0x07;
  } else {
    return 0xFFFD;
  }

  for (int i = 0; i < continuation && index < text.size(); i++) {
    const unsigned char next = static_cast<unsigned char>(text[index++]);
    if ((next & 0xC0) != 0x80)
      return 0xFFFD;
    codepoint = (codepoint << 6) | (next & 0x3F);
  }

  return codepoint;
}

} // namespace

bool PrologueEndingLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>(FONT_PATH);
  DialogueAsset *dialogue =
      context.getAssets().load<DialogueAsset>(DIALOGUE_PATH);
  if (this->font == nullptr || dialogue == nullptr)
    return false;

  const DialogueScript *script = dialogue->get(DIALOGUE_KEY);
  if (script == nullptr)
    return false;

  for (const DialogueEntry &entry : script->entries) {
    const auto *line = std::get_if<DialogueLine>(&entry);
    if (line == nullptr)
      continue;

    this->text = line->text;
    break;
  }

  return !this->text.empty();
}

void PrologueEndingLayer::update(double dt) {
  this->elapsed += static_cast<float>(dt);
}

void PrologueEndingLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->text.empty())
    return;

  const float fadeTime = this->elapsed - TEXT_DELAY;
  if (fadeTime <= 0.0f)
    return;

  const float centerX = SCREEN_WIDTH * 0.5f;
  const float centerY =
      SCREEN_HEIGHT * 0.5f - TEXT_START_OFFSET_Y * (1.0f - this->ease);
  const float width = canvas.measureString(*this->font, this->text);
  const float lineHeight = this->font->getLineHeight();

  float penX = centerX - width * 0.5f;
  const float penY = centerY - lineHeight * 0.5f;

  std::size_t index = 0;
  std::size_t charIndex = 0;
  while (index < this->text.size()) {
    const std::uint32_t codepoint = decodeUtf8(this->text, index);
    const BitmapFont::Glyph *glyph = this->font->getGlyph(codepoint);
    const float alpha = std::clamp(
        fadeTime * TEXT_CHAR_FADE_SPEED - static_cast<float>(charIndex), 0.0f,
        1.0f);
    if (glyph != nullptr) {
      if (alpha > 0.0f)
        canvas.draw(glyph->subtexture, penX, penY,
                    Color::WHITE.withAlpha(alpha), 0);
      penX += glyph->advance;
    }
    charIndex++;
  }
}

} // namespace celeste::game
