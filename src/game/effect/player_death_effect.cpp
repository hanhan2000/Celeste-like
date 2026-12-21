#include "game/effect/player_death_effect.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_space.h"
#include "game/asset/texture_atlas.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

namespace {

constexpr float tau = 2.0f * std::numbers::pi_v<float>;
constexpr float shadowOffsets[4][2] = {
    {-1.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, -1.0f}, {0.0f, 1.0f}};

float easeOutCubic(float value) {
  const float inverse = 1.0f - value;
  return 1.0f - inverse * inverse * inverse;
}

} // namespace

PlayerDeathEffect::PlayerDeathEffect(AssetScope &assets, CanvasSpace &space,
                                     int order) {
  TextureAtlas *atlas =
      assets.load<TextureAtlas>("atlases/Gameplay0/index.json");
  if (atlas != nullptr) {
    const Subtexture *hair = atlas->get("characters/player/hair00");
    if (hair != nullptr)
      this->hair = *hair;
  }

  this->setOrder(order);
  this->attach(space);
}

void PlayerDeathEffect::play(const Vec2 &center, int dashes) {
  this->center = center;
  this->elapsed = 0.0f;
  this->active = true;

  if (dashes == 0)
    this->hairColor = Color::fromHex(0x44B7FF);
  else if (dashes == 2)
    this->hairColor = Color::fromHex(0xFF6DEF);
  else
    this->hairColor = Color::fromHex(0xAC3232);
}

void PlayerDeathEffect::update(float dt) {
  if (!this->active)
    return;

  this->elapsed += dt;
  if (this->elapsed >= PlayerDeathEffect::DURATION)
    this->active = false;
}

void PlayerDeathEffect::draw(Canvas2D &canvas) {
  if (!this->active || this->hair.isEmpty())
    return;

  const float progress =
      std::min(this->elapsed / PlayerDeathEffect::DURATION, 1.0f);
  const Color color =
      static_cast<int>(std::floor(progress * 10.0f)) % 2 == 0
          ? this->hairColor
          : Color::WHITE;
  const float scale =
      progress < 0.5f
          ? 0.5f + progress
          : easeOutCubic(1.0f - (progress - 0.5f) * 2.0f);
  const float radius = easeOutCubic(progress) * 24.0f;
  const float halfWidth = this->hair.getSourceWidth() * 0.5f;
  const float halfHeight = this->hair.getSourceHeight() * 0.5f;
  const int depth = static_cast<int>(GameDepth::PlayerDeathEffect);

  for (int i = 0; i < 8; i++) {
    const float angle =
        (static_cast<float>(i) / 8.0f + progress * 0.25f) * tau;
    const Vec2 at = this->center + Vec2{std::cos(angle) * radius,
                                        std::sin(angle) * radius};

    for (const auto &offset : shadowOffsets) {
      canvas.push(at.getX() + offset[0], at.getY() + offset[1], scale, scale);
      canvas.draw(this->hair, -halfWidth, -halfHeight,
                  Color::fromHex(0x000000), depth);
      canvas.pop();
    }

    canvas.push(at.getX(), at.getY(), scale, scale);
    canvas.draw(this->hair, -halfWidth, -halfHeight, color, depth);
    canvas.pop();
  }
}

} // namespace celeste::game
