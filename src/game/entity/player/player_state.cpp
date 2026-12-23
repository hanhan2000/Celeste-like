#include "player_state.h"

#include "engine/event/event_manager.h"
#include "engine/scene/scene.h"
#include "game/entity/player/player_attribute.h"
#include "game/event/player_climb.h"
#include "game/event/player_dash.h"
#include "game/event/player_dash_particle.h"
#include "game/event/player_duck.h"
#include "game/event/player_jump.h"
#include "game/event/player_wall_slide.h"

#include <algorithm>
#include <cmath>

namespace celeste::game {

using namespace celeste::entity;
using namespace celeste::event;
using namespace celeste::math;
using namespace celeste::scene;

namespace {

constexpr float FAST_FALL_MAX_SPEED = 240.0f;
constexpr float MAX_FALL_CHANGE_SPEED = 300.0f;

float approach(float from, float to, float step) {
  return from > to ? std::max(from - step, to) : std::min(from + step, to);
}

void jump(Player &player, float inputX) {
  const PlayerAttribute &attribute = player.getAttribute();
  Vec2 &velocity = player.getController().getVelocity();

  player.consumeJumpBuffer();
  player.setAutoJump(false);
  player.setJumpGraceTimer(0.0f);
  player.setVarJumpTimer(attribute.getVarJumpTime());
  player.resetWallSlideTimer();

  velocity.setX(velocity.getX() + attribute.getJumpHBoost() * inputX);
  velocity.setY(-attribute.getJumpSpeed());
  velocity += player.getLiftBoost();
  player.setVarJumpSpeed(velocity.getY());

  player.setScale({.6f, 1.4f});
  if (!player.isDucking())
    player.setAnimationTrigger("jump");
}

void wallJump(Player &player, int direction, float inputX) {
  const PlayerAttribute &attribute = player.getAttribute();
  Vec2 &velocity = player.getController().getVelocity();

  player.consumeJumpBuffer();
  player.setAutoJump(false);
  player.setJumpGraceTimer(0.0f);
  player.setVarJumpTimer(attribute.getVarJumpTime());
  player.resetWallSlideTimer();

  velocity.setX(static_cast<float>(direction) * attribute.getWallJumpHSpeed());
  velocity.setY(-attribute.getJumpSpeed());
  velocity += player.getLiftBoost();
  player.setVarJumpSpeed(velocity.getY());

  if (inputX != 0.0f)
    player.forceMove(direction, attribute.getWallJumpForceTime());

  player.setScale({.6f, 1.4f});
  player.setAnimationTrigger("jump");
}

int resolveWallJumpDirection(Player &player) {
  const float distance = player.getAttribute().getWallJumpCheckDist();

  if (player.isWithinClimbBounds(1) &&
      player.isBlocked({1.0f, 0.0f}, distance))
    return -1;

  if (player.isWithinClimbBounds(-1) &&
      player.isBlocked({-1.0f, 0.0f}, distance))
    return 1;

  return 0;
}

void emitClimbEvent(Player &player, PlayerClimbType type) {
  Scene *scene = player.getScene();
  EventManager *events =
      scene != nullptr ? scene->getService<EventManager>() : nullptr;
  if (events != nullptr)
    events->emit(PlayerClimbEvent(type, player.getWallPoint()));
}

} // namespace

void PlayerNormalState::enter(Player &player) {
  this->maxFall = player.getAttribute().getMaxFallSpeed();

  if (player.getVarJumpTimer() <= 0.0f || !player.isJumpHeld())
    return;

  player.getController().setGravityScale(0.0f);
}

std::unique_ptr<EntityState<Player>> PlayerNormalState::update(Player &player,
                                                               float dt) {
  PlayerInput &input = player.getInput();
  const PlayerAttribute &attribute = player.getAttribute();
  const bool grounded = player.isOnGround();
  Scene *scene = player.getScene();
  EventManager *events =
      scene != nullptr ? scene->getService<EventManager>() : nullptr;

  const bool fastFalling =
      input.getDown() &&
      player.getController().getVelocity().getY() >=
          attribute.getMaxFallSpeed();
  this->maxFall =
      approach(this->maxFall,
               fastFalling ? FAST_FALL_MAX_SPEED : attribute.getMaxFallSpeed(),
               MAX_FALL_CHANGE_SPEED * dt);
  player.getController().setMaxFallSpeed(this->maxFall);

  if (fastFalling) {
    const float halfRange =
        (FAST_FALL_MAX_SPEED - attribute.getMaxFallSpeed()) * .5f;
    const float squashStart = attribute.getMaxFallSpeed() + halfRange;
    const float vy = player.getController().getVelocity().getY();
    if (vy >= squashStart) {
      const float amount =
          std::min(1.0f, (vy - squashStart) / halfRange);
      player.setScale({1.0f - .5f * amount, 1.0f + .5f * amount});
    }
  }

  // 撞头后结束可变跳，避免按住跳跃继续贴顶悬浮
  if (player.getController().didHitCeiling() &&
      player.getVarJumpTimer() < .15f)
    player.setVarJumpTimer(0.0f);

  float inputX = static_cast<float>(player.getMoveX());

  if (inputX != 0.0f) {
    const Direction direction =
        inputX > 0.0f ? Direction::RIGHT : Direction::LEFT;

    if (player.isDucking() && player.getDirection() != direction)
      player.setScale({.8f, 1.2f});

    player.setDirection(direction);
  }

  Vec2 &vel = player.getController().getVelocity();
  const Vec2 liftBoost = player.getLiftBoost();
  if (liftBoost.getY() < 0.0f &&
      player.getController().wasGrounded() && !grounded &&
      vel.getY() >= 0.0f)
    vel.setY(liftBoost.getY());

  const float facing = player.getDirection() == Direction::LEFT ? -1.0f : 1.0f;
  const bool movingAway =
      vel.getX() != 0.0f && (vel.getX() > 0.0f ? 1.0f : -1.0f) == -facing;

  const int hopDir = player.getClimbHopDir();
  if (hopDir != 0) {
    if (vel.getY() > 0.0f)
      player.clearClimbHopDir();
    else if (!player.isBlocked({static_cast<float>(hopDir), 0.0f})) {
      vel.setX(static_cast<float>(hopDir) * attribute.getClimbHopX());
      player.clearClimbHopDir();
    }
  }

  if (player.hasDashBuffered() && player.canUseDash()) {
    player.consumeDashBuffer();
    return std::make_unique<PlayerDashState>();
  }

  if (input.getGrab() && !player.isDucking() && !player.isTired() &&
      vel.getY() >= 0.0f && !movingAway &&
      player.isWithinClimbBounds(static_cast<int>(facing)) &&
      player.isBlocked({facing, 0.0f}))
    return std::make_unique<PlayerClimbState>();

  if (player.isDucking()) {
    if (!grounded) {
      if (vel.getY() > 0.0f && player.getJumpGraceTimer() <= 0.0f &&
          player.canUnduck())
        player.setDucking(false);
    } else if (!input.getDown() && player.canUnduck()) {
      player.setDucking(false);
      player.setScale({.8f, 1.2f});

      if (events != nullptr)
        events->emit(PlayerDuckEvent(PlayerDuckType::Stand));
    }
  } else if (grounded && input.getDown() && vel.getY() >= 0.0f) {
    player.setDucking(true);
    player.setScale({1.4f, .6f});

    if (events != nullptr)
      events->emit(PlayerDuckEvent(PlayerDuckType::Duck));
  }

  if (player.isDucking() && grounded) {
    vel.setX(approach(vel.getX(), 0.0f, attribute.getDuckFriction() * dt));
  } else {
    const float mult = grounded ? 1.0f : .65f;
    const float max = attribute.getMoveSpeed();
    const float accel =
        (std::fabs(vel.getX()) > max && (vel.getX() > 0 ? 1 : -1) == inputX)
            ? 400.0f
            : 1000.0f;

    vel.setX(approach(vel.getX(), max * inputX, accel * mult * dt));
  }

  if (player.hasJumpBuffered() &&
      (grounded || player.getJumpGraceTimer() > 0.0f)) {
    jump(player, inputX);

    if (events != nullptr)
      events->emit(PlayerJumpEvent(PlayerJumpType::Normal));
  } else if (player.hasJumpBuffered()) {
    const int wallDirection = resolveWallJumpDirection(player);

    if (wallDirection != 0 &&
        (!player.isDucking() || player.canUnduck())) {
      if (player.isDucking())
        player.setDucking(false);

      const bool facingWall =
          (wallDirection < 0 && player.getDirection() == Direction::RIGHT) ||
          (wallDirection > 0 && player.getDirection() == Direction::LEFT);

      if (input.getGrab() && facingWall && player.getStamina() > 0.0f) {
        if (!grounded)
          player.consumeStamina(attribute.getClimbJumpCost());

        jump(player, inputX);

        if (events != nullptr)
          events->emit(PlayerJumpEvent(facing > 0
                                           ? PlayerJumpType::ClimbRight
                                           : PlayerJumpType::ClimbLeft));
      } else {
        wallJump(player, wallDirection, inputX);

        if (events != nullptr)
          events->emit(PlayerJumpEvent(wallDirection < 0
                                           ? PlayerJumpType::WallRight
                                           : PlayerJumpType::WallLeft));
      }
    }
  }

  const bool wallSlideInput =
      inputX == facing || (inputX == 0.0f && input.getGrab());
  if (!grounded && wallSlideInput && !input.getDown() && vel.getY() >= 0.0f &&
      player.getWallSlideTimer() > 0.0f &&
      player.isWithinClimbBounds(static_cast<int>(facing)) &&
      player.isBlocked({facing, 0.0f}) && player.canUnduck()) {
    if (player.isDucking())
      player.setDucking(false);

    const float amount = std::clamp(
        player.getWallSlideTimer() / attribute.getWallSlideTime(), 0.0f, 1.0f);
    const float maxFall =
        attribute.getMaxFallSpeed() +
        (attribute.getWallSlideStartMax() - attribute.getMaxFallSpeed()) *
            amount;

    player.getController().setMaxFallSpeed(maxFall);
    player.setWallSlideDir(static_cast<int>(facing));

    if (player.getWallSlideTimer() > attribute.getWallSlideTime() * .65f &&
        events != nullptr)
      events->emit(
          PlayerWallSlideEvent(player.getCenter(), player.getWallSlideDir()));
  }

  if (player.getVarJumpTimer() > 0.0f && player.isJumpHeld()) {
    player.setVarJumpTimer(player.getVarJumpTimer() - dt);
    player.getController().setGravityScale(0.0f);
    vel.setY(std::min(vel.getY(), player.getVarJumpSpeed()));
  } else {
    player.setVarJumpTimer(0.0f);

    const float vy = vel.getY();
    if (player.isJumpHeld() && std::fabs(vy) < 40.0f)
      player.getController().setGravityScale(.5f);
    else
      player.getController().setGravityScale(1.0f);
  }

  return nullptr;
}

bool PlayerClimbState::slipCheck(Player &player) const {
  const Vec2 &position = player.getBody()->getPosition();
  const Vec2 size = player.getBody()->getBoundsSize();
  const float facing = player.getDirection() == Direction::LEFT ? -1.0f : 1.0f;
  const float x = facing > 0.0f ? position.getX() + size.getX()
                                : position.getX() - 1.0f;
  const float top = position.getY();

  return !player.isSolidAt({x, top + 4.0f}) &&
         !player.isSolidAt({x, top});
}

void PlayerClimbState::hop(Player &player) {
  const PlayerAttribute &attribute = player.getAttribute();
  const float facing = player.getDirection() == Direction::LEFT ? -1.0f : 1.0f;
  Vec2 &velocity = player.getController().getVelocity();

  velocity.setX(0.0f);
  velocity.setY(std::min(velocity.getY(), attribute.getClimbHopY()));
  player.setClimbHopDir(static_cast<int>(facing));
  player.forceMove(0, attribute.getClimbHopForceTime());
  emitClimbEvent(player, PlayerClimbType::ClimbLedge);
}

void PlayerClimbState::enter(Player &player) {
  const PlayerAttribute &attribute = player.getAttribute();

  player.setVarJumpTimer(0.0f);
  player.setAutoJump(false);
  player.getController().setGravityScale(0.0f);

  Vec2 &velocity = player.getController().getVelocity();
  velocity.setX(0.0f);
  velocity.setY(velocity.getY() * attribute.getClimbGrabYMult());

  player.resetWallSlideTimer();
  player.setClimbing(true);
  player.setClimbMove(0);

  emitClimbEvent(player, PlayerClimbType::Grab);

  this->noMoveTimer = attribute.getClimbNoMoveTime();
}

std::unique_ptr<EntityState<Player>> PlayerClimbState::update(Player &player,
                                                              float dt) {
  const PlayerAttribute &attribute = player.getAttribute();
  PlayerInput &input = player.getInput();
  const float facing = player.getDirection() == Direction::LEFT ? -1.0f : 1.0f;
  const float inputX = (input.getRight() ? 1.0f : 0.0f) -
                       (input.getLeft() ? 1.0f : 0.0f);

  this->noMoveTimer -= dt;

  if (player.hasJumpBuffered()) {
    Scene *scene = player.getScene();
    EventManager *events =
        scene != nullptr ? scene->getService<EventManager>() : nullptr;

    if (inputX == -facing) {
      wallJump(player, static_cast<int>(-facing), inputX);

      if (events != nullptr)
        events->emit(PlayerJumpEvent(facing > 0 ? PlayerJumpType::WallRight
                                                : PlayerJumpType::WallLeft));
    } else {
      if (!player.isOnGround())
        player.consumeStamina(attribute.getClimbJumpCost());

      jump(player, inputX);

      if (events != nullptr)
        events->emit(PlayerJumpEvent(facing > 0 ? PlayerJumpType::ClimbRight
                                                : PlayerJumpType::ClimbLeft));
    }

    return std::make_unique<PlayerNormalState>();
  }

  if (player.hasDashBuffered() && player.canUseDash()) {
    player.consumeDashBuffer();
    return std::make_unique<PlayerDashState>();
  }

  if (!input.getGrab()) {
    emitClimbEvent(player, PlayerClimbType::LetGo);
    return std::make_unique<PlayerNormalState>();
  }

  if (!player.isWithinClimbBounds(static_cast<int>(facing)) ||
      !player.isBlocked({facing, 0.0f})) {
    if (player.getController().getVelocity().getY() < 0.0f)
      this->hop(player);
    return std::make_unique<PlayerNormalState>();
  }

  float target = 0.0f;
  bool trySlip = this->noMoveTimer > 0.0f;

  if (this->noMoveTimer <= 0.0f) {
    if (input.getUp()) {
      if (player.isBlocked({0.0f, -1.0f})) {
        trySlip = true;
      } else if (this->slipCheck(player)) {
        this->hop(player);
        return std::make_unique<PlayerNormalState>();
      } else {
        target = attribute.getClimbUpSpeed();
      }
    } else if (input.getDown()) {
      if (!player.isOnGround())
        target = attribute.getClimbDownSpeed();
    } else {
      trySlip = true;
    }
  }

  if (trySlip && this->slipCheck(player))
    target = attribute.getClimbSlipSpeed();

  const int lastClimbMove =
      target < 0.0f ? -1 : (target > 0.0f ? 1 : 0);
  player.setClimbMove(lastClimbMove);

  Vec2 &velocity = player.getController().getVelocity();
  velocity.setY(
      approach(velocity.getY(), target, attribute.getClimbAccel() * dt));

  if (!input.getDown() && velocity.getY() > 0.0f &&
      !player.isBlocked({facing, 1.0f}))
    velocity.setY(0.0f);

  if (this->noMoveTimer <= 0.0f) {
    if (lastClimbMove < 0)
      player.consumeStamina(attribute.getClimbUpCost() * dt);
    else if (lastClimbMove == 0)
      player.consumeStamina(attribute.getClimbStillCost() * dt);
  }

  if (player.getStamina() <= 0.0f)
    return std::make_unique<PlayerNormalState>();

  return nullptr;
}

void PlayerClimbState::exit(Player &player) {
  player.getController().setGravityScale(1.0f);
  player.setClimbing(false);
  player.setClimbMove(0);
}

void PlayerDashState::enter(Player &player) {
  const PlayerAttribute &attribute = player.getAttribute();

  if (!player.isOnGround() && player.isDucking() && player.canUnduck())
    player.setDucking(false);

  this->dashB = player.getDashes() == 2;
  player.consumeDash();
  player.setDashCooldownTimer(attribute.getDashCooldown());
  player.setDashRefillCooldownTimer(attribute.getDashRefillCooldown());
  player.resetWallSlideTimer();
  player.setWallSlideDir(0);
  player.setVarJumpTimer(0.0f);

  player.getController().setGravityScale(0.0f);
  player.getController().setMaxFallSpeed(attribute.getMaxFallSpeed());
  player.getController().getVelocity() = Vec2{};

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

    player.getController().getVelocity() =
        this->direction * player.getAttribute().getDashSpeed();

    if (this->direction.getX() != 0.0f)
      player.setDirection(this->direction.getX() > 0.0f ? Direction::RIGHT
                                                        : Direction::LEFT);

    Scene *scene = player.getScene();
    EventManager *events =
        scene != nullptr ? scene->getService<EventManager>() : nullptr;
    if (events != nullptr)
      events->emit(PlayerDashEvent(this->direction, this->dashB));

    return nullptr;
  }

  this->particleTimer += dt;
  if (this->particleTimer >= PlayerDashState::DASH_PARTICLE_INTERVAL) {
    this->particleTimer -= PlayerDashState::DASH_PARTICLE_INTERVAL;

    const Vec2 &velocity = player.getController().getVelocity();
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
  player.getController().setGravityScale(1.0f);
  player.setAnimationBool("dashing", false);
}

void PlayerFrozenState::enter(Player &player) {
  player.getController().getVelocity() = {};
  player.getController().setGravityScale(0.0f);
  player.consumeJumpBuffer();
  player.consumeDashBuffer();
  player.setVarJumpTimer(0.0f);
}

std::unique_ptr<EntityState<Player>> PlayerFrozenState::update(Player &,
                                                               float) {
  return nullptr;
}

void PlayerFrozenState::exit(Player &player) {
  player.getController().setGravityScale(1.0f);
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
  Vec2 &velocity = player.getController().getVelocity();

  if (this->direction.getY() <= 0.0f)
    velocity = this->direction * attribute.getEndDashSpeed();

  if (velocity.getY() < 0.0f)
    velocity.setY(velocity.getY() * attribute.getEndDashUpMult());
}

} // namespace celeste::game
