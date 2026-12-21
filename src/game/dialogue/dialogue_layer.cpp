#include "game/dialogue/dialogue_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/asset/bitmap_font.h"
#include "engine/asset/texture.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene_layer_context.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::input;
using namespace celeste::render;

namespace {

// GameScene 的逻辑分辨率是 320x180，以下尺寸由原版 1080p 对白布局按 1/6 烘焙
constexpr float TEXTBOX_WIDTH = 1688.0f / 6.0f;
constexpr float TEXTBOX_HEIGHT = 272.0f / 6.0f;
constexpr float TEXTBOX_INNER_HEIGHT = 240.0f / 6.0f;
constexpr float TEXTBOX_BOTTOM_MARGIN = 58.0f / 6.0f;
// 世界前景深度最低到 -1000000，UI 必须更靠后
constexpr int BOX_DEPTH = -2000000;
constexpr int TEXT_DEPTH = -2000001;
const Color TEXT_COLOR = Color::fromHex(0xD3D3D3);

struct BoxDesc {
  const char *speaker;
  const char *path;
  float frameWidth;
  float frameHeight;
  float offsetX;
  float offsetY;
};

constexpr BoxDesc BOX_DESCS[] = {
    {"default", "ui/textbox/default.png", 281.0f, 45.0f, 0.0f, 0.0f},
    {"granny", "ui/textbox/granny.png", 300.0f, 67.0f, -6.0f, -7.0f},
    {"madeline", "ui/textbox/madeline.png", 300.0f, 67.0f, -5.0f, -5.0f},
};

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

std::uint32_t decodeCodepoint(const std::string &text, std::size_t start,
                              std::size_t length) {
  const unsigned char first = static_cast<unsigned char>(text[start]);
  if (length == 1)
    return first;

  std::uint32_t codepoint = 0;
  if (length == 2)
    codepoint = first & 0x1F;
  else if (length == 3)
    codepoint = first & 0x0F;
  else
    codepoint = first & 0x07;

  for (std::size_t i = 1; i < length; i++)
    codepoint = (codepoint << 6) |
                (static_cast<unsigned char>(text[start + i]) & 0x3F);
  return codepoint;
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

bool isClosingPunctuation(std::uint32_t codepoint) {
  switch (codepoint) {
  case ',':
  case '.':
  case '!':
  case '?':
  case ';':
  case ':':
  case 0x3001: // 、
  case 0x3002: // 。
  case 0xFF0C: // ，
  case 0xFF01: // ！
  case 0xFF1F: // ？
  case 0xFF1B: // ；
  case 0xFF1A: // ：
  case 0x2026: // …
  case 0x201D: // ”
  case 0x2019: // ’
  case 0x300D: // 」
  case 0x300F: // 』
  case 0x3011: // 】
  case 0xFF09: // ）
  case 0x300B: // 》
    return true;
  default:
    return false;
  }
}

std::vector<std::string> wrapText(const std::string &text,
                                  const BitmapFont &font, float maxWidth) {
  std::vector<std::string> lines;
  std::string current;
  float width = 0.0f;
  std::size_t currentCodepoints = 0;
  std::size_t lastLength = 0;
  float lastAdvance = 0.0f;
  std::size_t index = 0;

  while (index < text.size()) {
    const std::size_t start = index;
    const std::size_t length =
        std::min(utf8Length(static_cast<unsigned char>(text[index])),
                 text.size() - index);
    index += length;

    const std::uint32_t codepoint = decodeCodepoint(text, start, length);
    if (codepoint == '\n') {
      lines.push_back(current);
      current.clear();
      width = 0.0f;
      currentCodepoints = 0;
      lastLength = 0;
      lastAdvance = 0.0f;
      continue;
    }

    const BitmapFont::Glyph *glyph = font.getGlyph(codepoint);
    const float advance = glyph != nullptr ? glyph->advance : 0.0f;
    if (!current.empty() && width + advance > maxWidth) {
      if (isClosingPunctuation(codepoint) && currentCodepoints > 1) {
        // 避免行首出现标点，把上一字一起带到下一行
        const std::string moved =
            current.substr(current.size() - lastLength, lastLength);
        current.resize(current.size() - lastLength);
        lines.push_back(current);
        current = moved;
        width = lastAdvance;
        currentCodepoints = 1;
      } else if (!isClosingPunctuation(codepoint)) {
        lines.push_back(current);
        current.clear();
        width = 0.0f;
        currentCodepoints = 0;
      }
    }

    current.append(text, start, length);
    width += advance;
    currentCodepoints++;
    lastLength = length;
    lastAdvance = advance;
  }

  if (!current.empty() || lines.empty())
    lines.push_back(current);
  return lines;
}

} // namespace

DialogueLayer::DialogueLayer(std::vector<DialogueLine> entries)
    : entries(std::move(entries)) {}

bool DialogueLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>("fonts/chinese_16.json");
  if (this->font == nullptr)
    return false;

  for (const BoxDesc &desc : BOX_DESCS) {
    Texture *texture = context.getAssets().load<Texture>(desc.path);
    if (texture == nullptr)
      continue;

    this->boxes.emplace(
        desc.speaker,
        BoxStyle{texture, desc.frameWidth, desc.frameHeight, desc.offsetX,
                 desc.offsetY});
  }
  if (this->boxes.find("default") == this->boxes.end())
    return false;

  this->buildPages();

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->confirm(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_Z, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  return true;
}

void DialogueLayer::buildPages() {
  this->pages.clear();
  if (this->font == nullptr)
    return;

  const float lineHeight = this->font->getLineHeight() - 1.0f;
  if (lineHeight <= 0.0f)
    return;

  const int linesPerPage =
      static_cast<int>(TEXTBOX_INNER_HEIGHT / lineHeight);
  if (linesPerPage <= 0)
    return;

  const float padding =
      (TEXTBOX_HEIGHT - lineHeight * static_cast<float>(linesPerPage)) * .5f;
  const float maxLineWidth = TEXTBOX_WIDTH - padding * 2.0f;

  for (const DialogueLine &entry : this->entries) {
    Page page;
    page.speaker = entry.speaker;
    std::vector<std::string> wrapped =
        wrapText(entry.text, *this->font, maxLineWidth);

    for (std::string &line : wrapped) {
      if (static_cast<int>(page.lines.size()) >= linesPerPage) {
        this->pages.push_back(std::move(page));
        page = Page{};
        page.speaker = entry.speaker;
      }
      page.lines.push_back(std::move(line));
    }

    if (!page.lines.empty())
      this->pages.push_back(std::move(page));
  }

  for (Page &page : this->pages) {
    for (const std::string &line : page.lines)
      page.characterCount += countCodepoints(line);
  }

  if (this->pages.empty())
    this->done = true;
}

void DialogueLayer::confirm() {
  if (this->done || this->index >= this->pages.size())
    return;

  const Page &page = this->pages[this->index];
  const float length = static_cast<float>(page.characterCount);
  if (this->visibleChars < length) {
    this->visibleChars = length;
    return;
  }

  ++this->index;
  this->visibleChars = 0.0f;
  if (this->index < this->pages.size())
    return;

  this->done = true;
}

void DialogueLayer::update(double dt) {
  if (this->done || this->index >= this->pages.size())
    return;

  const float length =
      static_cast<float>(this->pages[this->index].characterCount);
  this->visibleChars = std::min(
      length, this->visibleChars +
                  static_cast<float>(dt) * DialogueLayer::TYPE_SPEED);
}

void DialogueLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->done || this->index >= this->pages.size())
    return;

  const Page &page = this->pages[this->index];
  if (page.lines.empty())
    return;

  auto styleIt = this->boxes.find(page.speaker);
  if (styleIt == this->boxes.end())
    styleIt = this->boxes.find("default");
  if (styleIt == this->boxes.end() || styleIt->second.texture == nullptr)
    return;

  const BoxStyle &style = styleIt->second;
  const View2D &view = canvas.getView();
  const float boxX = (view.size.getX() - TEXTBOX_WIDTH) * .5f;
  const float boxY = view.size.getY() - TEXTBOX_BOTTOM_MARGIN - TEXTBOX_HEIGHT;
  const float boxCenterX = boxX + TEXTBOX_WIDTH * .5f;
  const float boxCenterY = boxY + TEXTBOX_HEIGHT * .5f;

  // 与 Celeste MTexture.DrawCentered 对齐：DrawOffset = -offset，
  // 贴图左上角 = 框中心 - frame 尺寸 / 2 - offset
  Texture *texture = style.texture;
  canvas.draw(*texture, boxCenterX - style.frameWidth * .5f - style.offsetX,
              boxCenterY - style.frameHeight * .5f - style.offsetY,
              static_cast<float>(texture->getWidth()),
              static_cast<float>(texture->getHeight()), Color::WHITE,
              BOX_DEPTH);

  const float lineHeight = this->font->getLineHeight() - 1.0f;
  if (lineHeight <= 0.0f)
    return;

  const float textTop =
      boxCenterY - lineHeight * static_cast<float>(page.lines.size()) * .5f;
  std::size_t remaining = static_cast<std::size_t>(this->visibleChars);

  for (std::size_t i = 0; i < page.lines.size() && remaining > 0; i++) {
    const std::string &line = page.lines[i];
    const float lineWidth = canvas.measureString(*this->font, line);
    const std::string visible = prefixByCodepoints(line, remaining);

    canvas.drawString(*this->font, visible, boxCenterX - lineWidth * .5f,
                      textTop + lineHeight * static_cast<float>(i),
                      TEXT_COLOR, TEXT_DEPTH);

    const std::size_t length = countCodepoints(line);
    remaining = remaining > length ? remaining - length : 0;
  }
}

} // namespace celeste::game
