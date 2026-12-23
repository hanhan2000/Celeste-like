#include "game/effect/player_dash_trail.h"

#include "engine/render/canvas2d.h"
#include "engine/render/canvas_space.h"
#include "game/entity/player/player.h"
#include "game/entity/player/player_hair.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::math;
using namespace celeste::render;

PlayerDashTrail::PlayerDashTrail(Player &player, CanvasSpace &space, int order)
    : player(player) {
  this->setOrder(order);
  this->attach(space);
}

void PlayerDashTrail::onDash(bool dashB) {
  this->pendingFirst = true;
  this->pendingSecond = false;
  this->dashB = dashB;
}

void PlayerDashTrail::onDead() {
  this->pendingFirst = false;
  this->pendingSecond = false;
  this->clear();
}

void PlayerDashTrail::add(const PlayerSnapshot &visual, const Color &color) {
  if (this->snapshots.size() >= PlayerDashTrail::MAX_SNAPSHOTS)
    return;

  Snapshot snapshot;
  snapshot.visual = visual;
  snapshot.color = color;
  this->snapshots.push_back(snapshot);
}

void PlayerDashTrail::update(float dt) {
  for (Snapshot &snapshot : this->snapshots)
    snapshot.elapsed += dt;

  this->snapshots.erase(
      std::remove_if(this->snapshots.begin(), this->snapshots.end(),
                     [](const Snapshot &snapshot) {
                       return snapshot.elapsed >= PlayerDashTrail::DURATION;
                     }),
      this->snapshots.end());

  if (this->pendingFirst) {
    this->pendingFirst = false;
    this->capture();
    this->pendingSecond = true;
    this->secondDelay = PlayerDashTrail::SECOND_DELAY;
    return;
  }

  if (!this->pendingSecond)
    return;

  this->secondDelay -= dt;
  if (this->secondDelay > 0.0f)
    return;

  this->pendingSecond = false;
  this->capture();
}

void PlayerDashTrail::capture() {
  if (this->player.isDead())
    return;

  const Color color =
      this->dashB ? PlayerHair::NORMAL_COLOR : PlayerHair::USED_COLOR;
  this->add(this->player.captureSnapshot(), color);
}

void PlayerDashTrail::clear() { this->snapshots.clear(); }

void PlayerDashTrail::draw(Canvas2D &canvas) {
  if (this->snapshots.empty())
    return;

  canvas.setSilhouette(true);

  for (const Snapshot &snapshot : this->snapshots) {
    const float progress =
        std::min(snapshot.elapsed / PlayerDashTrail::DURATION, 1.0f);
    // 原版：0.75 * (1 - Ease.CubeOut(t)) = 0.75 * (1 - t)^3
    const float remaining = 1.0f - progress;
    const float alpha = PlayerDashTrail::INITIAL_ALPHA * remaining * remaining *
                        remaining;

    PlayerDashTrail::drawVisual(canvas, snapshot.visual,
                                snapshot.color.withAlpha(alpha));
  }

  canvas.setSilhouette(false);
}

void PlayerDashTrail::drawVisual(Canvas2D &canvas,
                                 const PlayerSnapshot &visual,
                                 const Color &color) {
  const int depth = static_cast<int>(GameDepth::Player) + 1;

  for (int i = PlayerSnapshot::HAIR_NODE_COUNT - 1; i >= 0; i--) {
    Texture *texture = i == 0 ? visual.bangsTexture : visual.hairTexture;
    if (texture == nullptr)
      continue;

    const float scale =
        i == 0 ? 1.0f
               : .25f + (1.0f - static_cast<float>(i) /
                                    PlayerSnapshot::HAIR_NODE_COUNT) * .75f;
    const float width =
        texture->getWidth() * scale * std::fabs(visual.scale.getX());
    const float height = texture->getHeight() * scale;
    const Vec2 &node = visual.hairNodes[i];
    const bool flip = i == 0 && !visual.hairFacingRight;

    if (flip) {
      const float centerX = std::floor(node.getX());
      canvas.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
    }

    canvas.draw(*texture, node.getX() - width * .5f,
                node.getY() - height * .5f, width, height, color, depth);

    if (flip)
      canvas.pop();
  }

  const Subtexture &frame = visual.frame;
  if (frame.isEmpty())
    return;

  const float canvasX =
      visual.position.getX() +
      (visual.bodySize.getX() - frame.getSourceWidth()) * .5f;
  const float canvasY =
      visual.position.getY() +
      (visual.bodySize.getY() - frame.getSourceHeight());
  const float scaleX =
      static_cast<float>(visual.facing) * visual.scale.getX();
  const float scaleY = visual.scale.getY();

  if (scaleX != 1.0f || scaleY != 1.0f) {
    const float centerX = std::floor(canvasX + frame.getSourceWidth() * .5f);
    const float anchorY = canvasY + frame.getSourceHeight();
    canvas.push(centerX * (1.0f - scaleX), anchorY * (1.0f - scaleY), scaleX,
                scaleY);
  }

  canvas.draw(frame, canvasX, canvasY, color, depth);

  if (scaleX != 1.0f || scaleY != 1.0f)
    canvas.pop();
}

} // namespace celeste::game
