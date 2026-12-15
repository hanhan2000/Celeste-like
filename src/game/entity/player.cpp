#include "game/entity/player.h"

#include "engine/asset/animation.h"
#include "engine/asset/texture.h"
#include "engine/input/action.h"
#include "engine/physics/vec.h"
#include <algorithm>
#include <cmath>

float approach(float from, float to, float step) {
  return from > to ? std::max(from - step, to) : std::min(from + step, to);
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

void Player::draw(Paint &paint) {
  const Frame *frame = this->animationManager->getCurrentFrame();
  if (frame == nullptr)
    return;

  Subtexture subtexture = frame->getSubtexture();

  Texture *texture = subtexture.getTexture();
  const Vec2 &pos = this->getBody()->getTransform()->getPosition();
  const Vec2 &size = this->getBody()->getSize();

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
