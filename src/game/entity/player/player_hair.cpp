#include "game/entity/player/player_hair.h"

#include "engine/asset/asset_scope.h"
#include "engine/render/canvas2d.h"
#include "engine/render/texture.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::math;
using namespace celeste::render;

PlayerHair::PlayerHair(AssetScope &assets) {
  this->hairTexture = assets.load<Texture>("entity/player/hair/hair0.png");
  this->bangsTexture = assets.load<Texture>("entity/player/hair/bangs0.png");
}

void PlayerHair::reset() { this->initialized = false; }

void PlayerHair::update(float dt, const Vec2 &head, bool facingRight) {
  this->facingRight = facingRight;

  if (!this->initialized) {
    for (int i = 0; i < this->NODE_COUNT; i++) {
      this->nodes[i] = head;
      this->previousNode[i] = head;
    }

    this->initialized = true;
    return;
  }

  for (int i = 0; i < this->NODE_COUNT; i++)
    this->previousNode[i] = this->nodes[i];

  this->nodes[0] = head;

  const float facing = this->facingRight ? 1.0f : -1.0f;
  Vec2 target = head + Vec2(-facing * 1.0f, 2.0f);

  auto approach = [](const Vec2 &from, const Vec2 &target, float step) {
    return Vec2{
        from.getX() + std::clamp(target.getX() - from.getX(), -step, step),
        from.getY() + std::clamp(target.getY() - from.getY(), -step, step)};
  };

  for (int i = 1; i < this->NODE_COUNT; i++) {
    const float speed =
        (1.0f - static_cast<float>(i) / this->NODE_COUNT * .5f) * 64.0f;
    this->nodes[i] = approach(this->nodes[i], target, speed * dt);

    const Vec2 delta = this->nodes[i] - this->nodes[i - 1];
    const float distance = delta.length();
    if (distance > 3.0f)
      this->nodes[i] = this->nodes[i - 1] + delta * (3.0f / distance);

    target = this->nodes[i] + Vec2(-facing * .5f, 2.0f);
  }
}

void PlayerHair::updateColor(float dt, int dashes, int maxDashes) {
  if (!this->colorInitialized) {
    this->colorInitialized = true;
    this->lastDashes = dashes;

    if (dashes == 0 && dashes < maxDashes)
      this->color = PlayerHair::USED_COLOR;
    else if (dashes == 2)
      this->color = PlayerHair::TWO_DASH_COLOR;
    else
      this->color = PlayerHair::NORMAL_COLOR;
    return;
  }

  if (dashes == 0 && dashes < maxDashes) {
    const float amount = std::min(1.0f, 6.0f * dt);
    this->color = this->color.lerp(PlayerHair::USED_COLOR, amount);
  } else {
    if (this->lastDashes != dashes) {
      this->color = PlayerHair::FLASH_COLOR;
      this->flashTimer = PlayerHair::FLASH_TIME;
    } else if (this->flashTimer > 0.0f) {
      this->color = PlayerHair::FLASH_COLOR;
      this->flashTimer -= dt;
    } else if (dashes == 2) {
      this->color = PlayerHair::TWO_DASH_COLOR;
    } else {
      this->color = PlayerHair::NORMAL_COLOR;
    }
  }

  this->lastDashes = dashes;
}

void PlayerHair::present(float alpha, const Vec2 &head, bool facingRight) {
  if (!this->initialized)
    return;

  this->facingRight = facingRight;
  this->displayNodes[0] = head;

  for (int i = 1; i < this->NODE_COUNT; i++) {
    const Vec2 &from = this->previousNode[i];
    const Vec2 &to = this->nodes[i];

    this->displayNodes[i] = from + (to - from) * alpha;

    const Vec2 delta = this->displayNodes[i] - this->displayNodes[i - 1];
    const float distance = delta.length();

    if (distance <= 3.0f)
      continue;

    this->displayNodes[i] =
        this->displayNodes[i - 1] + delta * (3.0f / distance);
  }
}

void PlayerHair::capture(PlayerSnapshot &snapshot) const {
  snapshot.hairFacingRight = this->facingRight;
  snapshot.hairTexture = this->hairTexture;
  snapshot.bangsTexture = this->bangsTexture;
  for (int i = 0; i < PlayerHair::NODE_COUNT; i++)
    snapshot.hairNodes[i] = this->nodes[i];
}

void PlayerHair::draw(Canvas2D &canvas, int depth,
                      float horizontalScale) const {
  if (!this->initialized)
    return;

  for (int i = this->NODE_COUNT - 1; i >= 0; i--) {
    Texture *texture = i == 0 ? this->bangsTexture : this->hairTexture;
    if (texture == nullptr)
      continue;

    const float scale =
        i == 0
            ? 1.0f
            : .25f + (1.0f - static_cast<float>(i) / this->NODE_COUNT) * .75f;

    const float width =
        texture->getWidth() * scale * std::fabs(horizontalScale);
    const float height = texture->getHeight() * scale;
    const Vec2 &node = this->displayNodes[i];
    const bool flip = i == 0 && !this->facingRight;

    if (flip) {
      const float centerX = std::floor(node.getX());
      canvas.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
    }

    canvas.draw(*texture, node.getX() - width * .5f, node.getY() - height * .5f,
                width, height, this->color, depth);

    if (flip)
      canvas.pop();
  }
}

} // namespace celeste::game
