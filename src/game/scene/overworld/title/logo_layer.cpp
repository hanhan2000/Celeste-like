#include "game/scene/overworld/title/logo_layer.h"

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

namespace {

constexpr float LOGO_ENTER_DURATION = 0.6f;
constexpr float LOGO_LEAVE_DURATION = 0.6f;
constexpr float LOGO_TEXT_OFFSET_Y = 200.0f;
constexpr float BG_FADE_SPEED = 2.0f;
constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr int BG_DEPTH = 100;

constexpr float VERSION_X = 80.0f;
constexpr float VERSION_BOTTOM_Y = 1000.0f;
constexpr float VERSION_SCALE = 0.5f;

constexpr float CONFIRM_RIGHT_X = 1840.0f;
constexpr float CONFIRM_BOTTOM_Y = 1000.0f;
constexpr float REFLECTION_SLICE_HEIGHT = 4.0f;

constexpr const char *ATLAS_PATH = "atlases/TitleLogo/index.json";
constexpr const char *VERSION_TEXT = "hanhan2000";
constexpr const char *TITLE_FIRST_INPUT_SOUND_PATH =
    "audio/sfx/ui/title_firstinput.ogg";

const Color VERSION_COLOR = Color::fromHex(0x483D8B);

} // namespace

LogoLayer::LogoLayer(std::function<void()> enterHandler,
                       std::function<void()> confirmHandler,
                       std::function<void(const char *)> soundHandler,
                       std::function<void()> leaveFinishedHandler,
                       bool animateEnter)
    : enterHandler(std::move(enterHandler)),
      confirmHandler(std::move(confirmHandler)),
      soundHandler(std::move(soundHandler)),
      leaveHandler(std::move(leaveFinishedHandler)),
      animateEnter(animateEnter) {}

LogoLayer::~LogoLayer() = default;

bool LogoLayer::onLoad(SceneLayerContext &context) {
  this->atlas = context.getAssets().load<TextureAtlas>(ATLAS_PATH);
  if (this->atlas == nullptr)
    return false;

  this->logo = this->atlas->get("title/logo");
  this->wordmark = this->atlas->get("title/wordmark");
  this->confirmKey = this->atlas->get("keyboard/c");
  this->versionFont =
      context.getAssets().load<BitmapFont>("fonts/chinese.json");

  if (this->logo == nullptr || this->wordmark == nullptr ||
      this->confirmKey == nullptr || this->versionFont == nullptr)
    return false;

  Action confirm;
  confirm.set(ActionType::PRESS, [this] { this->handleConfirm(); });

  InputMapping &mapping = context.getInput().getMapping();
  mapping.bind(KeyCode::KEY_ENTER, confirm);
  mapping.bind(KeyCode::KEY_C, confirm);
  return true;
}

void LogoLayer::onEnter() {
  this->state = this->animateEnter ? State::Entering : State::Visible;
  this->stateTime = 0.0f;
  this->bgFade = this->animateEnter ? 0.0f : 1.0f;

  if (this->enterHandler != nullptr)
    this->enterHandler();
}

void LogoLayer::handleConfirm() {
  if (this->state != State::Visible)
    return;

  if (this->soundHandler != nullptr)
    this->soundHandler(TITLE_FIRST_INPUT_SOUND_PATH);

  // 原版 OuiTitleScreen.Leave：确认后镜头立刻进入绕山旋转，随后标志淡出、黑底渐显。
  if (this->confirmHandler != nullptr)
    this->confirmHandler();

  this->state = State::Leaving;
  this->stateTime = 0.0f;
}

void LogoLayer::update(double dt) {
  const float seconds = static_cast<float>(dt);
  this->time += seconds;

  if (this->state == State::Entering) {
    this->stateTime += seconds;
    this->bgFade = std::min(1.0f, this->bgFade + BG_FADE_SPEED * seconds);
    if (this->stateTime >= LOGO_ENTER_DURATION)
      this->state = State::Visible;
  } else if (this->state == State::Leaving) {
    this->stateTime += seconds;
    if (this->stateTime < LOGO_LEAVE_DURATION) {
      this->bgFade = std::min(1.0f, this->bgFade + BG_FADE_SPEED * seconds);
      return;
    }

    // 原版 OuiTitleScreen.Leave：标志淡出后才由 FadeBgTo(0) 露出山体。
    this->bgFade = std::max(0.0f, this->bgFade - BG_FADE_SPEED * seconds);
    if (this->bgFade <= 0.0f) {
      this->state = State::Hidden;
      auto handler = std::move(this->leaveHandler);
      if (handler != nullptr)
        handler();
    }
  } else if (this->state == State::Visible) {
    this->bgFade = std::min(1.0f, this->bgFade + BG_FADE_SPEED * seconds);
  }
}

void LogoLayer::draw(Canvas2D &canvas) const {
  if (this->state == State::Hidden)
    return;

  if (this->bgFade > 0.0f)
    canvas.drawRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
                    Color::fromHex(0x000000, this->bgFade), BG_DEPTH);

  float alpha = 1.0f;
  float textOffsetY = 0.0f;

  if (this->state == State::Entering) {
    const float progress =
        std::min(1.0f, this->stateTime / LOGO_ENTER_DURATION);
    alpha = progress;
    textOffsetY =
        LOGO_TEXT_OFFSET_Y * (1.0f - Easing::cubicInOut(progress));
  } else if (this->state == State::Leaving) {
    const float progress =
        std::min(1.0f, this->stateTime / LOGO_LEAVE_DURATION);
    alpha = 1.0f - progress;
    textOffsetY = LOGO_TEXT_OFFSET_Y * Easing::cubicInOut(progress);
  }

  if (alpha <= 0.0f)
    return;

  const float frameWidth = this->logo->getSourceWidth();
  const float frameHeight = this->logo->getSourceHeight();
  const float logoScale = 0.5f + 0.5f * std::sin(alpha * 1.5707963f);

  canvas.push(frameWidth * 0.5f, frameHeight * 0.5f, logoScale, logoScale);
  canvas.draw(*this->logo, -frameWidth * 0.5f, -frameHeight * 0.5f,
              Color::WHITE.withAlpha(alpha), 0);
  canvas.pop();

  this->drawReflection(canvas, logoScale, alpha);

  if (this->versionFont != nullptr) {
    canvas.push(VERSION_X, VERSION_BOTTOM_Y + textOffsetY, VERSION_SCALE,
                VERSION_SCALE);
    canvas.drawString(*this->versionFont, VERSION_TEXT, 0.0f,
                      -this->versionFont->getLineHeight(),
                      VERSION_COLOR, 0);
    canvas.pop();
  }

  if (this->confirmKey != nullptr) {
    canvas.push(CONFIRM_RIGHT_X, CONFIRM_BOTTOM_Y + textOffsetY);
    canvas.draw(*this->confirmKey, -this->confirmKey->getSourceWidth(),
                -this->confirmKey->getSourceHeight(),
                Color::WHITE.withAlpha(alpha), 0);
    canvas.pop();
  }
}

void LogoLayer::drawReflection(Canvas2D &canvas, float logoScale,
                                float alpha) const {
  Texture *texture = this->wordmark->getTexture();
  if (texture == nullptr)
    return;

  const float logoWidth = this->logo->getSourceWidth();
  const float logoHeight = this->logo->getSourceHeight();
  const float wordWidth = this->wordmark->getWidth();
  const float wordHeight = this->wordmark->getHeight();
  const float scale =
      this->wordmark->getSourceWidth() / logoWidth * logoScale;
  const float startY = logoHeight * 0.5f + logoHeight * 0.5f * scale;
  const int sliceCount =
      static_cast<int>(wordHeight / REFLECTION_SLICE_HEIGHT);

  if (sliceCount <= 0)
    return;

  const float textureWidth = static_cast<float>(texture->getWidth());
  const float textureHeight = static_cast<float>(texture->getHeight());
  const float u0 = this->wordmark->getX() / textureWidth;
  const float u1 = (this->wordmark->getX() + wordWidth) / textureWidth;
  const float phaseStep =
      6.2831853f / static_cast<float>(sliceCount) * 2.0f;
  float phase = this->time * 3.0f;

  for (int i = 0; i < sliceCount; i++) {
    const float progress =
        static_cast<float>(i) / static_cast<float>(sliceCount);
    const float sourceY =
        this->wordmark->getY() + wordHeight -
        REFLECTION_SLICE_HEIGHT * static_cast<float>(i + 1);
    const float v0 = sourceY / textureHeight;
    const float v1 = (sourceY + REFLECTION_SLICE_HEIGHT) / textureHeight;
    const float sliceAlpha =
        Easing::cubicIn(1.0f - progress) * alpha * 0.9f;
    const float sway = std::sin(phase) * 32.0f * progress;
    const float anchorY =
        startY + static_cast<float>(i + 1) * REFLECTION_SLICE_HEIGHT * scale;

    canvas.push(logoWidth * 0.5f + sway, anchorY, scale, -scale);
    canvas.drawRegion(*texture, -wordWidth * 0.5f, 0.0f, wordWidth,
                      REFLECTION_SLICE_HEIGHT, u0, v0, u1, v1,
                      Color::WHITE.withAlpha(sliceAlpha), 0);
    canvas.pop();

    phase +=
        phaseStep *
        (std::sin(this->time +
                  static_cast<float>(i) * 6.2831853f * 0.04f) +
         1.0f);
  }
}

} // namespace celeste::game
