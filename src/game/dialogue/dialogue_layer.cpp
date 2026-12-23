#include "game/dialogue/dialogue_layer.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/bitmap_font.h"
#include "engine/render/texture.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/scene/scene.h"
#include "engine/scene/scene_layer_context.h"
#include "engine/scene/scene_layer_stack.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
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
constexpr float PORTRAIT_DRAW_SIZE = 240.0f;
constexpr float PORTRAIT_PADDING = 16.0f;
constexpr float PORTRAIT_AREA_WIDTH =
    PORTRAIT_DRAW_SIZE + PORTRAIT_PADDING * 2.0f;
constexpr float PORTRAIT_TEXT_OFFSET = 256.0f;
constexpr int BOX_DEPTH = 0;
constexpr int PORTRAIT_DEPTH = -1;
constexpr int TEXT_DEPTH = -2;
const Color TEXT_COLOR = Color::fromHex(0xD3D3D3);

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

DialogueLayer::~DialogueLayer() { this->tasks.cancelAll(); }

bool DialogueLayer::onLoad(scene::SceneLayerContext &context) {
  this->font = context.getAssets().load<BitmapFont>("fonts/chinese.json");
  if (this->font == nullptr)
    return false;

  this->textboxes =
      context.getAssets().load<TextboxAsset>("ui/textbox/styles.json");
  if (this->textboxes == nullptr ||
      this->textboxes->getStyle("default") == nullptr)
    return false;

  this->portraits =
      context.getAssets().load<PortraitAsset>("ui/portraits/portraits.json");
  this->portraitWiggle.configure(0.4f, 4.0f);
  this->taskRunner = &context.getStack().getScene().getTaskRunner();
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

  this->lineHeight = this->font->getLineHeight() - 1.0f;
  if (this->lineHeight <= 0.0f)
    return;

  this->linesPerPage =
      static_cast<int>(TEXTBOX_INNER_HEIGHT / this->lineHeight);
  if (this->linesPerPage <= 0)
    return;

  this->innerTextPadding =
      (TEXTBOX_HEIGHT -
       this->lineHeight * static_cast<float>(this->linesPerPage)) *
      .5f;
  this->maxLineWidthNoPortrait =
      TEXTBOX_WIDTH - this->innerTextPadding * 2.0f;
  this->maxLineWidth =
      this->maxLineWidthNoPortrait - PORTRAIT_AREA_WIDTH;

  for (const DialogueEntry &entry : this->script.entries) {
    if (const auto *trigger = std::get_if<DialogueTrigger>(&entry)) {
      this->items.emplace_back(Trigger{trigger->id, trigger->silent});
      continue;
    }

    const DialogueLine &line = std::get<DialogueLine>(entry);
    Page page;
    page.speaker = line.speaker;
    page.portrait = line.portrait;
    const float lineMaxWidth = line.portrait.sprite.empty()
                                   ? this->maxLineWidthNoPortrait
                                   : this->maxLineWidth;
    std::vector<std::string> wrapped =
        wrapText(line.text, *this->font, lineMaxWidth);

    for (std::string &wrappedLine : wrapped) {
      if (static_cast<int>(page.lines.size()) >= this->linesPerPage) {
        this->addPage(std::move(page));
        page = Page{};
        page.speaker = line.speaker;
        page.portrait = line.portrait;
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
      this->applyPortrait(DialoguePortrait{});
      return;
    }

    if (Page *page = std::get_if<Page>(&this->items[this->index])) {
      this->visiblePage = page;
      this->visibleChars = 0.0f;
      this->boxVisible = true;
      this->applyPortrait(page->portrait);
      return;
    }

    const Trigger &trigger = std::get<Trigger>(this->items[this->index]);
    if (!trigger.silent) {
      this->boxVisible = false;
      this->applyPortrait(DialoguePortrait{});
    }

    if (this->onTrigger) {
      this->triggerTask =
          this->tasks.start(*this->taskRunner, this->onTrigger(trigger.id));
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
    this->syncPortraitAnimation();
    return;
  }

  ++this->index;
  this->advance();
}

void DialogueLayer::update(double dt) {
  if (this->done)
    return;

  if (this->triggerRunning) {
    this->updatePortraitAnimation(static_cast<float>(dt));
    if (!this->triggerTask.isDone())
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
  this->updatePortraitAnimation(static_cast<float>(dt));
}

void DialogueLayer::applyPortrait(const DialoguePortrait &portrait) {
  const PortraitSpriteData *sprite = nullptr;
  if (!portrait.sprite.empty() && this->portraits != nullptr)
    sprite = this->portraits->getSprite(portrait.sprite);

  if (sprite == nullptr) {
    this->portraitPlayer.clear();
    this->currentPortrait = DialoguePortrait{};
    this->portraitTyping = false;
    this->portraitBegin = false;
    return;
  }

  const bool spriteChanged = this->portraitPlayer.getSprite() != sprite;
  const bool animationChanged =
      this->currentPortrait.animation != portrait.animation;
  this->currentPortrait = portrait;
  if (spriteChanged)
    this->portraitPlayer.setSprite(sprite);

  if (spriteChanged || animationChanged) {
    this->portraitBegin = this->playPortraitAnimation("begin_", true);
    if (!this->portraitBegin)
      this->playPortraitAnimation("idle_", true);
  } else {
    this->playPortraitAnimation("idle_", false);
  }

  this->portraitTyping = false;
  if (portrait.pop)
    this->portraitWiggle.start();
}

bool DialogueLayer::playPortraitAnimation(const char *prefix, bool restart) {
  const PortraitSpriteData *sprite = this->portraitPlayer.getSprite();
  if (sprite == nullptr)
    return false;

  const std::string id =
      std::string(prefix) + this->currentPortrait.animation;
  if (this->portraitPlayer.play(id, restart))
    return true;

  if (std::string_view(prefix) == "idle_")
    return this->portraitPlayer.play("idle_normal", restart);
  return false;
}

void DialogueLayer::syncPortraitAnimation() {
  if (this->portraitPlayer.getSprite() == nullptr ||
      this->visiblePage == nullptr || this->portraitBegin)
    return;

  const bool typing =
      this->visibleChars <
      static_cast<float>(this->visiblePage->characterCount);
  if (typing == this->portraitTyping)
    return;

  this->portraitTyping = typing;
  if (typing)
    this->playPortraitAnimation("talk_", false);
  else
    this->playPortraitAnimation("idle_", false);
}

void DialogueLayer::updatePortraitAnimation(float dt) {
  this->portraitWiggle.update(dt);
  this->portraitPlayer.update(dt);

  if (this->portraitBegin && this->portraitPlayer.isFinished()) {
    this->portraitBegin = false;
    this->portraitTyping = false;
    this->playPortraitAnimation("idle_", true);
  }

  this->syncPortraitAnimation();
}

void DialogueLayer::draw(Canvas2D &canvas) const {
  if (this->font == nullptr || this->done || !this->boxVisible ||
      this->visiblePage == nullptr)
    return;

  const Page &page = *this->visiblePage;
  if (page.lines.empty())
    return;

  const PortraitSpriteData *portrait = this->portraitPlayer.getSprite();
  const TextboxStyleData *style = nullptr;
  if (this->textboxes != nullptr) {
    if (portrait != nullptr)
      style = this->textboxes->getStyle(portrait->textbox);
    if (style == nullptr)
      style = this->textboxes->getStyle(page.speaker);
    if (style == nullptr)
      style = this->textboxes->getStyle("default");
  }
  if (style == nullptr || style->texture == nullptr)
    return;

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
  Texture *texture = style->texture.get();
  canvas.draw(*texture, boxCenterX - style->frameWidth * .5f - style->offsetX,
              boxCenterY - style->frameHeight * .5f - style->offsetY,
              static_cast<float>(texture->getWidth()),
              static_cast<float>(texture->getHeight()), Color::WHITE,
              BOX_DEPTH);

  this->drawPortrait(canvas, boxX, boxY);

  if (this->lineHeight <= 0.0f)
    return;

  const bool hasPortrait = portrait != nullptr;
  const float lineWidth =
      hasPortrait ? this->maxLineWidth : this->maxLineWidthNoPortrait;
  const bool portraitOnLeft =
      hasPortrait && this->currentPortrait.side == PortraitSide::Left;
  const float textCenterX =
      boxX + this->innerTextPadding +
      (portraitOnLeft ? PORTRAIT_TEXT_OFFSET : 0.0f) + lineWidth * .5f;

  // 与原版 FancyText.Text.Draw 一致：整页按最宽行作为块宽，各行共用左边界
  float blockWidth = 0.0f;
  for (const std::string &line : page.lines)
    blockWidth =
        std::max(blockWidth, canvas.measureString(*this->font, line));
  const float textLeft = textCenterX - blockWidth * .5f;
  const float textTop =
      boxCenterY -
      this->lineHeight * static_cast<float>(page.lines.size()) * .5f;
  std::size_t remaining = static_cast<std::size_t>(this->visibleChars);

  for (std::size_t i = 0; i < page.lines.size() && remaining > 0; i++) {
    const std::string &line = page.lines[i];
    const std::string visible = prefixByCodepoints(line, remaining);

    canvas.drawString(*this->font, visible, textLeft,
                      textTop + this->lineHeight * static_cast<float>(i),
                      TEXT_COLOR, TEXT_DEPTH);

    const std::size_t length = countCodepoints(line);
    remaining = remaining > length ? remaining - length : 0;
  }
}

void DialogueLayer::drawPortrait(Canvas2D &canvas, float boxX,
                                 float boxY) const {
  const PortraitSpriteData *sprite = this->portraitPlayer.getSprite();
  if (sprite == nullptr || sprite->texture == nullptr)
    return;

  const PortraitFrame *frame = this->portraitPlayer.getFrame();
  if (frame == nullptr)
    return;

  const float scale = PORTRAIT_DRAW_SIZE / std::max(sprite->frameSize, 1.0f);
  const float wiggle = .9f + this->portraitWiggle.getValue() * .1f;
  const float width = frame->width * scale * wiggle;
  const float height = frame->height * scale * wiggle;
  const float centerX =
      boxX + (this->currentPortrait.side == PortraitSide::Left
                  ? PORTRAIT_PADDING + PORTRAIT_DRAW_SIZE * .5f
                  : TEXTBOX_WIDTH - PORTRAIT_PADDING -
                        PORTRAIT_DRAW_SIZE * .5f);
  const float centerY = boxY + TEXTBOX_HEIGHT * .5f;

  const float texWidth = static_cast<float>(sprite->texture->getWidth());
  const float texHeight = static_cast<float>(sprite->texture->getHeight());
  float u0 = frame->x / texWidth;
  float v0 = frame->y / texHeight;
  float u1 = (frame->x + frame->width) / texWidth;
  float v1 = (frame->y + frame->height) / texHeight;

  // 原版右侧头像默认镜像，Flipped 再取反一次
  if ((this->currentPortrait.side == PortraitSide::Right) !=
      this->currentPortrait.flip)
    std::swap(u0, u1);
  if (this->currentPortrait.upsideDown)
    std::swap(v0, v1);

  canvas.drawRegion(*sprite->texture, centerX - width * .5f,
                    centerY - height * .5f, width, height, u0, v0, u1, v1,
                    Color::WHITE, PORTRAIT_DEPTH);
}

} // namespace celeste::game
