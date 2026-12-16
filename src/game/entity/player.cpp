#include "game/entity/player.h"

#include "engine/asset/animation.h"
#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "engine/input/action.h"
#include "engine/physics/vec.h"
#include "game/asset/player_animation.h"
#include <algorithm>
#include <cmath>

PlayerHair::PlayerHair(AssetManager &assetManager) {
  this->hairTexture = assetManager.get<Texture>("entity/player/hair/hair0.png");
  this->bangsTexture =
      assetManager.get<Texture>("entity/player/hair/bangs0.png");
}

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

void PlayerHair::draw(Paint &paint, float alpha, const Vec2 &head,
                      bool facingRight) const {
  if (!this->initialized)
    return;

  Vec2 displayNodes[this->NODE_COUNT];
  displayNodes[0] = head;

  for (int i = 1; i < this->NODE_COUNT; i++) {
    const Vec2 &from = this->previousNode[i];
    const Vec2 &to = this->nodes[i];

    displayNodes[i] = from + (to - from) * alpha;

    const Vec2 delta = displayNodes[i] - displayNodes[i - 1];
    const float distance = delta.length();

    if (distance <= 3.0f)
      continue;

    displayNodes[i] = displayNodes[i - 1] + delta * (3.0f / distance);
  }

  for (int i = this->NODE_COUNT - 1; i >= 0; i--) {
    Texture *texture = i == 0 ? this->bangsTexture : this->hairTexture;
    if (texture == nullptr)
      continue;

    const float scale =
        i == 0
            ? 1.0f
            : .25f + (1.0f - static_cast<float>(i) / this->NODE_COUNT) * .75f;

    const float width = texture->getWidth() * scale;
    const float height = texture->getHeight() * scale;
    const Vec2 &node = displayNodes[i];
    const bool flip = i == 0 && !this->facingRight;

    if (flip) {
      const float centerX = std::floor(node.getX());
      paint.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
    }

    paint.draw(texture->getId(), node.getX() - width * .5f,
               node.getY() - height * .5f, width, height, .675f, .196f, .196f);

    if (flip)
      paint.pop();
  }
}

void Player::bind(InputController &inputController) {
  Action right;
  right
      .set(ActionType::PRESS,
           [this]() { this->getController()->setRight(true); })
      .set(ActionType::RELEASE,
           [this]() { this->getController()->setRight(false); });

  Action left;
  left.set(ActionType::PRESS,
           [this]() { this->getController()->setLeft(true); })
      .set(ActionType::RELEASE,
           [this]() { this->getController()->setLeft(false); });

  Action up;
  up.set(ActionType::PRESS, [this]() {
      this->state = "lookup";
    }).set(ActionType::RELEASE, [this]() { this->state = "idle"; });

  Action down;
  down.set(ActionType::PRESS, [this]() {}).set(ActionType::RELEASE, [this]() {
  });

  Action jump;
  jump.set(ActionType::PRESS,
           [this]() {
             this->controller->setJump(true);
             this->jumpBufferTimer = .1f;
           })
      .set(ActionType::RELEASE, [this]() { this->controller->setJump(false); });

  inputController.getMapping()->bind(KeyCode::KEY_RIGHT, right);
  inputController.getMapping()->bind(KeyCode::KEY_LEFT, left);
  inputController.getMapping()->bind(KeyCode::KEY_UP, up);
  inputController.getMapping()->bind(KeyCode::KEY_C, jump);
}

void Player::update(float dt) {
  // 简单实现交互
  float inputX = 0.0f;

  if (this->controller->getLeft())
    inputX -= 1.0f;
  if (this->controller->getRight())
    inputX += 1.0f;

  if (inputX != 0.0f)
    this->setDirection(inputX > 0.0f ? Direction::RIGHT : Direction::LEFT);

  Vec2 &vel = this->body->getVelocity();
  const float mult = this->body->getGrounded() ? 1.0f : .65f;
  const float max = this->getAttribute().getMoveSpeed();
  const float accel =
      (std::fabs(vel.getX()) > max && (vel.getX() > 0 ? 1 : -1) == inputX)
          ? 400.0f
          : 1000.0f;

  auto approach = [](float from, float to, float step) {
    return from > to ? std::max(from - step, to) : std::min(from + step, to);
  };

  vel.setX(approach(vel.getX(), max * inputX, accel * mult * dt));

  this->animationManager->play(this->state, dt);
  if (this->body->getGrounded())
    this->jumpGraceTimer = .1f;
  else if (this->jumpGraceTimer > 0.0f)
    this->jumpGraceTimer -= dt;

  if (this->jumpBufferTimer > 0.0f)
    this->jumpBufferTimer -= dt;

  if (this->jumpBufferTimer > 0.0f &&
      (this->body->getGrounded() || this->jumpGraceTimer > 0.0f)) {
    this->body->getVelocity().setY(-this->getAttribute().getJumpSpeed());
    this->body->getVelocity().setX(this->body->getVelocity().getX() +
                                   40.0 * inputX);
    this->varJumpTimer = .2f;
    this->jumpBufferTimer = 0.0f;
    this->jumpGraceTimer = 0.0f;
  }

  if (this->varJumpTimer > 0.0f && this->controller->getJump()) {
    this->varJumpTimer -= dt;
    this->body->setGravityScale(0.0f);
  } else {
    this->varJumpTimer = 0.0f;

    const float vy = this->body->getVelocity().getY();
    if (this->controller->getJump() && std::fabs(vy) < 40.0f)
      this->body->setGravityScale(.5f);
    else
      this->body->setGravityScale(1.0f);
  }
}

void Player::lastUpdate(float dt) {
  const Frame *base = this->animationManager->getCurrentFrame();

  if (base == nullptr)
    return;

  const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

  const Vec2 &pos = this->body->getPosition();
  const Vec2 &size = this->body->getSize();
  const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;

  const Vec2 head{pos.getX() + size.getX() * .5f +
                      frame->getHairOffsetX() * facing,
                  pos.getY() + size.getY() - 9.0f + frame->getHairOffsetY()};

  this->hair->update(dt, head, facing > 0.0f);
}

void Player::draw(Paint &paint) {
  const Frame *base = this->animationManager->getCurrentFrame();
  if (base == nullptr)
    return;

  const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

  const Vec2 &pos = this->getBody()->getTransform()->getPosition();
  const Vec2 &size = this->getBody()->getSize();
  const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;

  const Vec2 head = {pos.getX() + size.getX() * .5f +
                         frame->getHairOffsetX() * facing,
                     pos.getY() + size.getY() - 9.0f + frame->getHairOffsetY()};

  this->hair->draw(paint, 1.0f, head, facing > 0.0f);

  Subtexture subtexture = frame->getSubtexture();

  const float canvasX =
      pos.getX() + (size.getX() - subtexture.getSourceWidth()) * .5f;
  const float canvasY =
      pos.getY() + (size.getY() - subtexture.getSourceHeight());

  const bool flipX = this->direction == Direction::LEFT;
  if (flipX) {
    const float centerX =
        std::floor(canvasX + subtexture.getSourceWidth() * .5f);
    paint.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
  }

  paint.draw(subtexture, canvasX, canvasY);

  if (flipX)
    paint.pop();
}

Direction Player::getDirection() const { return this->direction; }

void Player::setDirection(Direction direction) { this->direction = direction; }

PlayerController *Player::getController() const { return this->controller; }

Vec2 Player::getCenter() const {
  const Vec2 &pos = this->body->getTransform()->getPosition();
  const Vec2 size = this->body->getSize();

  return {pos.getX() + size.getX() * .5f, pos.getY() + size.getY() * .5f};
}

Vec2 Player::getFoot() const { return {0, 0}; }
