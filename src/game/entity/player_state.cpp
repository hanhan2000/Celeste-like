#include "player_state.h"

#include "engine/event/event_manager.h"
#include "engine/scenes/scene.h"
#include "game/entity/player_attribute.h"
#include "game/event/player_dash_particle.h"
#include "game/event/player_wall_slide.h"

#include <algorithm>
#include <cmath>

std::unique_ptr<EntityState<Player>> PlayerNormalState::update(Player &player,
                                                               float dt) {
  PlayerInput &input = player.getInput();
  const PlayerAttribute &attribute = player.getAttribute();
  Body2D *body = player.getBody();
  const bool grounded = body->getGrounded();

  body->setMaxFallSpeed(attribute.getMaxFallSpeed());

  float inputX = 0.0f;

  if (input.getLeft())
    inputX -= 1.0f;
  if (input.getRight())
    inputX += 1.0f;

  if (inputX != 0.0f)
    player.setDirection(inputX > 0.0f ? Direction::RIGHT : Direction::LEFT);

  if (player.hasDashBuffered() && player.canUseDash()) {
    player.consumeDashBuffer();
    return std::make_unique<PlayerDashState>();
  }

  Vec2 &vel = body->getVelocity();
  const float mult = grounded ? 1.0f : .65f;
  const float max = attribute.getMoveSpeed();
  const float accel =
      (std::fabs(vel.getX()) > max && (vel.getX() > 0 ? 1 : -1) == inputX)
          ? 400.0f
          : 1000.0f;

  auto approach = [](float from, float to, float step) {
    return from > to ? std::max(from - step, to) : std::min(from + step, to);
  };

  vel.setX(approach(vel.getX(), max * inputX, accel * mult * dt));

  if (player.hasJumpBuffered() &&
      (grounded || player.getJumpGraceTimer() > 0.0f)) {
    player.consumeJumpBuffer();
    vel.setY(-attribute.getJumpSpeed());
    vel.setX(vel.getX() + 40.0 * inputX);

    this->varJumpTimer = .2f;
    player.setJumpGraceTimer(0.0f);
    player.resetWallSlideTimer();

    player.setAnimationTrigger("jump");
  }

  const float facing = player.getDirection() == Direction::LEFT ? -1.0f : 1.0f;
  if (!grounded && inputX == facing && !input.getDown() && vel.getY() >= 0.0f &&
      player.getWallSlideTimer() > 0.0f && player.isBlocked({facing, 0.0f})) {
    const float amount = std::clamp(
        player.getWallSlideTimer() / attribute.getWallSlideTime(), 0.0f, 1.0f);
    const float maxFall =
        attribute.getMaxFallSpeed() +
        (attribute.getWallSlideStartMax() - attribute.getMaxFallSpeed()) *
            amount;

    body->setMaxFallSpeed(maxFall);
    player.setWallSlideDir(static_cast<int>(facing));

    if (player.getWallSlideTimer() > attribute.getWallSlideTime() * .65f) {
      Scene *scene = player.getScene();
      EventManager *events =
          scene != nullptr ? scene->getService<EventManager>() : nullptr;
      if (events != nullptr)
        events->emit(
            PlayerWallSlideEvent(player.getCenter(), player.getWallSlideDir()));
    }
  }

  if (this->varJumpTimer > 0.0f && input.getJump()) {
    this->varJumpTimer -= dt;
    body->setGravityScale(0.0f);
  } else {
    this->varJumpTimer = 0.0f;

    const float vy = vel.getY();
    if (input.getJump() && std::fabs(vy) < 40.0f)
      body->setGravityScale(.5f);
    else
      body->setGravityScale(1.0f);
  }

  return nullptr;
}

void PlayerDashState::enter(Player &player) {
  const PlayerAttribute &attribute = player.getAttribute();

  this->dashB = player.getDashes() == 2;
  player.consumeDash();
  player.setDashCooldownTimer(attribute.getDashCooldown());
  player.setDashRefillCooldownTimer(attribute.getDashRefillCooldown());
  player.resetWallSlideTimer();
  player.setWallSlideDir(0);

  Body2D *body = player.getBody();
  body->setGravityScale(0.0f);
  body->setMaxFallSpeed(attribute.getMaxFallSpeed());
  body->getVelocity() = Vec2{};

  player.setAnimationTrigger("dash");
  player.setAnimationBool("dashing", true);

  this->timeLeft = attribute.getDashTime();
  this->particleTimer = 0.0f;
  this->resolved = false;
}

std::unique_ptr<EntityState<Player>> PlayerDashState::update(Player &player,
                                                             float dt) {
  if (!this->resolved) {
    this->resolved = true;
    this->direction = PlayerDashState::resolveDirection(player);

    Body2D *body = player.getBody();
    body->getVelocity() =
        this->direction * player.getAttribute().getDashSpeed();

    if (this->direction.getX() != 0.0f)
      player.setDirection(this->direction.getX() > 0.0f ? Direction::RIGHT
                                                        : Direction::LEFT);

    return nullptr;
  }

  this->particleTimer += dt;
  if (this->particleTimer >= PlayerDashState::DASH_PARTICLE_INTERVAL) {
    this->particleTimer -= PlayerDashState::DASH_PARTICLE_INTERVAL;

    const Vec2 &velocity = player.getBody()->getVelocity();
    Scene *scene = player.getScene();
    EventManager *events =
        scene != nullptr ? scene->getService<EventManager>() : nullptr;
    if ((velocity.getX() != 0.0f || velocity.getY() != 0.0f) &&
        events != nullptr)
      events->emit(PlayerDashParticleEvent(player.getCenter(), this->direction,
                                           this->dashB));
  }

  this->timeLeft -= dt;
  if (this->timeLeft > 0.0f)
    return nullptr;

  this->finish(player);
  return std::make_unique<PlayerNormalState>();
}

void PlayerDashState::exit(Player &player) {
  player.getBody()->setGravityScale(1.0f);
  player.setAnimationBool("dashing", false);
}

Vec2 PlayerDashState::resolveDirection(Player &player) {
  PlayerInput &input = player.getInput();

  const float x =
      (input.getRight() ? 1.0f : 0.0f) - (input.getLeft() ? 1.0f : 0.0f);
  const float y =
      (input.getDown() ? 1.0f : 0.0f) - (input.getUp() ? 1.0f : 0.0f);

  if (x == 0.0f && y == 0.0f)
    return {player.getDirection() == Direction::LEFT ? -1.0f : 1.0f, 0.0f};

  const Vec2 aim{x, y};
  return aim * (1.0f / aim.length());
}

void PlayerDashState::finish(Player &player) {
  const PlayerAttribute &attribute = player.getAttribute();
  Vec2 &velocity = player.getBody()->getVelocity();

  if (this->direction.getY() <= 0.0f)
    velocity = this->direction * attribute.getEndDashSpeed();

  if (velocity.getY() < 0.0f)
    velocity.setY(velocity.getY() * attribute.getEndDashUpMult());
}
