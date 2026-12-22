#include "game/effect/title_overlay.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/blend_mode.h"
#include "engine/render/canvas2d.h"
#include "engine/render/texture.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

namespace {

constexpr float SCREEN_WIDTH = 1920.0f;
constexpr float SCREEN_HEIGHT = 1080.0f;
constexpr float OVERLAY_ALPHA = 0.45f;
constexpr float OVERLAY_SCROLL_X = 32.0f;
constexpr float OVERLAY_SCROLL_Y = 20.0f;
constexpr int OVERLAY_LAYER = 2;

constexpr const char *OVERLAY_PATH = "textures/title/overlay.png";

} // namespace

TitleOverlay::TitleOverlay() {
  this->setTopLevel(true);
  this->setBlendMode(BlendMode::Additive);
  this->setLayer(OVERLAY_LAYER);
}

bool TitleOverlay::open(AssetScope &assets) {
  this->overlay = assets.load<Texture>(OVERLAY_PATH);
  if (this->overlay == nullptr)
    return false;

  this->overlay->setWrap(true);
  this->overlay->setLinear(true);
  return true;
}

void TitleOverlay::setAlpha(float value) {
  this->alpha = std::clamp(value, 0.0f, 1.0f);
}

void TitleOverlay::update(double dt) {
  this->timer += static_cast<float>(dt);
}

void TitleOverlay::draw(Canvas2D &canvas) {
  if (this->overlay == nullptr)
    return;

  const float offsetX = std::fmod(this->timer * OVERLAY_SCROLL_X, SCREEN_WIDTH);
  const float offsetY =
      std::fmod(this->timer * OVERLAY_SCROLL_Y, SCREEN_HEIGHT);
  const float u0 = -offsetX / SCREEN_WIDTH;
  const float v0 = -offsetY / SCREEN_HEIGHT;

  const float overlayAlpha = OVERLAY_ALPHA * this->alpha;
  if (overlayAlpha <= 0.0f)
    return;

  const Color overlayColor{overlayAlpha, overlayAlpha, overlayAlpha,
                           overlayAlpha};
  canvas.drawRegion(*this->overlay, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, u0,
                    v0, u0 + 1.0f, v0 + 1.0f, overlayColor, 0);
}

} // namespace celeste::game
