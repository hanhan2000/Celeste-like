#include "player_state.h"

#include <algorithm>
#include <cmath>

std::unique_ptr<EntityState<Player>> PlayerNormalState::update(Player &player,
                                                               float dt) {
  PlayerInput &input = player.getInput();

  const bool grounded = player.getBody()->getGrounded();

  if (grounded)
    this->fastJump = false;

  float inputX = 0.0f;

  if (input.getLeft())
    inputX -= 1.0f;
  if (input.getRight())
    inputX += 1.0f;

  if (inputX != 0.0f)
    player.setDirection(inputX > 0.0f ? Direction::RIGHT : Direction::LEFT);

  Body2D *body = player.getBody();
  const bool pushing =
      grounded && inputX != 0.0f && player.isBlocked({inputX, 0.0f});

  if (input.consumeJumpPressed())
    this->jumpBufferTimer = .1f;

  Vec2 &vel = body->getVelocity();
  const float mult = grounded ? 1.0f : .65f;
  const float max = player.getAttribute().getMoveSpeed();
  const float accel =
      (std::fabs(vel.getX()) > max && (vel.getX() > 0 ? 1 : -1) == inputX)
          ? 400.0f
          : 1000.0f;

  auto approach = [](float from, float to, float step) {
    return from > to ? std::max(from - step, to) : std::min(from + step, to);
  };

  vel.setX(approach(vel.getX(), max * inputX, accel * mult * dt));

  if (grounded)
    this->jumpGraceTimer = .1f;
  else if (this->jumpGraceTimer > 0.0f)
    this->jumpGraceTimer -= dt;

  if (this->jumpBufferTimer > 0.0f)
    this->jumpBufferTimer -= dt;

  if (this->jumpBufferTimer > 0.0f &&
      (grounded || this->jumpGraceTimer > 0.0f)) {
    player.getBody()->getVelocity().setY(-player.getAttribute().getJumpSpeed());
    player.getBody()->getVelocity().setX(
        player.getBody()->getVelocity().getX() + 40.0 * inputX);

    this->varJumpTimer = .2f;
    this->jumpBufferTimer = 0.0f;
    this->jumpGraceTimer = 0.0f;

    player.setAnimationTrigger("jump");
  }

  if (this->varJumpTimer > 0.0f && input.getJump()) {
    this->varJumpTimer -= dt;
    player.getBody()->setGravityScale(0.0f);
  } else {
    this->varJumpTimer = 0.0f;

    const float vy = player.getBody()->getVelocity().getY();
    if (input.getJump() && std::fabs(vy) < 40.0f)
      player.getBody()->setGravityScale(.5f);
    else
      player.getBody()->setGravityScale(1.0f);
  }

  if (vel.getY() < 0.0f && std::fabs(vel.getX()) > max)
    this->fastJump = true;

  if (!grounded && vel.getY() >= PlayerNormalState::MAX_FALL_SPEED)
    this->fastJump = true;

  const bool falling = !grounded && vel.getY() >= 0.0f;

  player.setAnimationBool("moving", inputX != 0.0f);
  player.setAnimationBool("pushing", pushing);
  player.setAnimationBool("lookUp", grounded && input.getUp() && !pushing);
  player.setAnimationBool("grounded", grounded);
  player.setAnimationBool("falling", falling);
  player.setAnimationBool("fastJump", this->fastJump);

  return nullptr;
}
