#include "game/dialogue/dialogue_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/texture.h"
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

// 对白运行在独立的 1920x1080 屏幕空间画布上，使用原版 1080p 布局
constexpr float TEXTBOX_WIDTH = 1688.0f;
constexpr float TEXTBOX_HEIGHT = 272.0f;
constexpr float TEXTBOX_INNER_HEIGHT = 240.0f;
constexpr float TEXTBOX_TOP_MARGIN = 58.0f;
constexpr float TEXTBOX_BOTTOM_MARGIN = 58.0f;
constexpr int BOX_DEPTH = 0;
constexpr int TEXT_DEPTH = -1;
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
    {"default", "ui/textbox/default.png", 1688.0f, 272.0f, 0.0f, 0.0f},
    {"granny", "ui/textbox/granny.png", 1800.0f, 402.0f, -36.0f, -42.0f},
    {"madeline", "ui/textbox/madeline.png", 1800.0f, 402.0f, -30.0f, -30.0f},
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

DialogueLayer::DialogueLayer(DialogueScript script,
                             DialogueTriggerHandler onTrigger)
    : script(std::move(script)), onTrigger(std::move(onTrigger)) {
  this->anchor = this->script.anchor;
}

bool DialogueLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>("fonts/chinese.json");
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

  this->buildItems();

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->confirm(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_Z, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  return true;
}

void DialogueLayer::addPage(Page page) {
  for (const std::string &line : page.lines)
    page.characterCount += countCodepoints(line);

  this->items.emplace_back(std::move(page));
}

void DialogueLayer::buildItems() {
  this->items.clear();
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

  for (const DialogueEntry &entry : this->script.entries) {
    if (const auto *trigger = std::get_if<DialogueTrigger>(&entry)) {
      this->items.emplace_back(Trigger{trigger->index, trigger->silent});
      continue;
    }

    const DialogueLine &line = std::get<DialogueLine>(entry);
    Page page;
    page.speaker = line.speaker;
    std::vector<std::string> wrapped =
        wrapText(line.text, *this->font, maxLineWidth);

    for (std::string &wrappedLine : wrapped) {
      if (static_cast<int>(page.lines.size()) >= linesPerPage) {
        this->addPage(std::move(page));
        page = Page{};
        page.speaker = line.speaker;
      }
      page.lines.push_back(std::move(wrappedLine));
    }

    if (!page.lines.empty())
      this->addPage(std::move(page));
  }

  if (this->items.empty()) {
    this->done = true;
    return;
  }

  this->advance();
}

void DialogueLayer::advance() {
  while (!this->done) {
    if (this->index >= this->items.size()) {
      this->done = true;
      this->boxVisible = false;
      return;
    }

    if (Page *page = std::get_if<Page>(&this->items[this->index])) {
      this->visiblePage = page;
      this->visibleChars = 0.0f;
      this->boxVisible = true;
      return;
    }

    const Trigger &trigger = std::get<Trigger>(this->items[this->index]);
    if (!trigger.silent)
      this->boxVisible = false;

    if (this->onTrigger) {
      this->triggerTask = this->onTrigger(trigger.index);
      this->triggerRunning = true;
      return;
    }

    ++this->index;
  }
}

void DialogueLayer::confirm() {
  if (this->done || this->triggerRunning || this->visiblePage == nullptr)
    return;

  const float length =
      static_cast<float>(this->visiblePage->characterCount);
  if (this->visibleChars < length) {
    this->visibleChars = length;
    return;
  }

  ++this->index;
  this->advance();
}

void DialogueLayer::update(double dt) {
  if (this->done)
    return;

  if (this->triggerRunning) {
    if (!this->triggerTask.update(static_cast<float>(dt)))
      return;

    this->triggerRunning = false;
    ++this->index;
    this->advance();
    return;
  }

  if (this->visiblePage == nullptr)
    return;

  const float length =
      static_cast<float>(this->visiblePage->characterCount);
  this->visibleChars = std::min(
      length, this->visibleChars + static_cast<float>(dt) * TYPE_SPEED);
}

void DialogueLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->done || !this->boxVisible ||
      this->visiblePage == nullptr)
    return;

  const Page &page = *this->visiblePage;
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
  float boxY = TEXTBOX_TOP_MARGIN;
  if (this->anchor == DialogueAnchor::Middle)
    boxY = (view.size.getY() - TEXTBOX_HEIGHT) * .5f;
  else if (this->anchor == DialogueAnchor::Bottom)
    boxY = view.size.getY() - TEXTBOX_BOTTOM_MARGIN - TEXTBOX_HEIGHT;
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
