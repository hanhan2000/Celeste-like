#include "game/entity/player.h"

#include "engine/asset/asset_scope.h"
#include "engine/event/event_manager.h"
#include "engine/input/action.h"
#include "engine/input/input_context.h"
#include "engine/physics/world2d.h"
#include "engine/scene/scene.h"
#include "game/asset/animation.h"
#include "game/asset/player_frame.h"
#include "game/asset/texture_atlas.h"
#include "game/entity/player_attribute.h"
#include "game/entity/player_state.h"
#include "game/event/entity_land.h"
#include "game/event/player_climb.h"
#include "game/event/player_dead.h"
#include "game/event/player_footstep.h"
#include "game/event/player_respawn.h"
#include "game/event/player_wall_slide.h"
#include "game/physics_layers.h"
#include "game/render/depth.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace celeste::game {

using namespace celeste::animation;
using namespace celeste::asset;
using namespace celeste::core;
using namespace celeste::event;
using namespace celeste::input;
using namespace celeste::math;
using namespace celeste::physics;
using namespace celeste::render;
using namespace celeste::scene;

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

void PlayerFlash::update(float dt) {
  this->timer += dt;
  if (this->timer < PlayerFlash::INTERVAL)
    return;

  this->timer -= PlayerFlash::INTERVAL;
  this->visible = !this->visible;
}

Color PlayerFlash::getColor(bool tired) const {
  if (!tired || !this->visible)
    return Color::WHITE;

  return PlayerFlash::TIRED_COLOR;
}

Player::Player() {
  this->body->addBoxColliderFromTopLeft(
      {Player::BODY_WIDTH, Player::BODY_HEIGHT});
  this->body->setMode(BodyMode::Kinematic);
  this->body->getFilter() =
      CollisionFilter{LayerPlayer, LayerWorld | LayerObstacle};
  this->body->setPosition({this->getX(), this->getY()});
  this->body->setPushable(true);
  this->body->setPushBlockedHandler(
      [this](const Vec2 &displacement, const Body2D &pusher) {
        return this->onPushBlocked(displacement, pusher);
      });
  this->controller.setMaxFallSpeed(this->getAttribute().getMaxFallSpeed());

  this->renderPosition = this->body->getPosition();

  this->light.color = Color::WHITE;
  this->light.intensity = 1.0f;
  this->light.startRadius = 32.0f;
  this->light.endRadius = 64.0f;

  this->dashes = this->getAttribute().getMaxDashes();
  this->wallSlideTimer = this->getAttribute().getWallSlideTime();
  this->stamina = this->getAttribute().getClimbMaxStamina();
  this->varJumpSpeed = -this->getAttribute().getJumpSpeed();

  this->stateMachine.change(*this, std::make_unique<PlayerNormalState>());
}

PlayerAttribute &Player::getAttribute() { return this->playerAttribute; }

const PlayerAttribute &Player::getAttribute() const {
  return this->playerAttribute;
}

bool Player::getLight(LightSource &light) const {
  if (!this->isVisible())
    return false;

  light = this->light;
  return true;
}

void Player::die() {
  if (this->dead)
    return;

  this->dead = true;
  this->onGround = false;
  this->clearCameraAnchor();
  this->carryingGoldenBerry = false;
  this->strawberryTrail.clear();
  this->wallSlideLoopActive = false;
  this->controller.getVelocity() = {};
  this->controller.setExternalSupport(nullptr);
  this->controller.clearSupportVelocity();
  this->controller.setGravityScale(0.0f);
  this->body->setEnabled(false);
  this->setVisible(false);

  Scene *scene = this->getScene();
  EventManager *events =
      scene != nullptr ? scene->getService<EventManager>() : nullptr;

  if (events != nullptr)
    events->emit(PlayerDeadEvent(*this, this->getCenter()));
}

bool Player::onPushBlocked(const Vec2 &, const Body2D &) {
  this->die();
  return true;
}

Vec2 Player::getLiftBoost() const {
  Vec2 lift = this->controller.getSupportVelocity();

  if (std::fabs(lift.getX()) > Player::MAX_LIFT_BOOST_X)
    lift.setX(lift.getX() > 0.0f ? Player::MAX_LIFT_BOOST_X
                                 : -Player::MAX_LIFT_BOOST_X);

  if (lift.getY() > 0.0f)
    lift.setY(0.0f);
  else if (lift.getY() < -Player::MAX_LIFT_BOOST_Y)
    lift.setY(-Player::MAX_LIFT_BOOST_Y);

  return lift;
}

void Player::respawn(const Vec2 &foot) {
  if (!this->dead || this->physics == nullptr)
    return;

  this->dead = false;
  this->frozen = false;
  this->setDucking(false);
  this->setVisible(true);

  this->climbing = false;
  this->climbMove = 0;
  this->wallSlideDir = 0;
  this->previousFrame = nullptr;
  this->scale = {1.0f, 1.0f};

  this->onTransition();

  this->jumpGraceTimer = 0.0f;
  this->dashCooldownTimer = 0.0f;
  this->dashRefillCooldownTimer = 0.0f;
  this->fastJump = false;

  this->controller.setGravityScale(1.0f);
  this->controller.setMaxFallSpeed(this->getAttribute().getMaxFallSpeed());

  const Vec2 size = this->body->getBoundsSize();

  this->controller.detach();
  this->body->setEnabled(true);
  this->body->setPosition(
      {foot.getX() - size.getX() * .5f, foot.getY() - size.getY()});
  this->body->resetInterpolation();
  this->controller.attach(*this->physics, *this->body);

  this->renderPosition = this->body->getPosition();
  this->stateMachine.change(*this, std::make_unique<PlayerNormalState>());
  this->animator.setInitialState("idle");

  if (this->hair != nullptr)
    this->hair->reset();

  Scene *scene = this->getScene();
  EventManager *events =
      scene != nullptr ? scene->getService<EventManager>() : nullptr;

  if (events != nullptr)
    events->emit(PlayerRespawnEvent(*this));
}

void Player::setFrozen(bool value) {
  if (this->frozen == value)
    return;

  this->frozen = value;
  if (value)
    this->stateMachine.change(*this, std::make_unique<PlayerFrozenState>());
  else
    this->stateMachine.change(*this, std::make_unique<PlayerNormalState>());
}

void Player::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  PhysicsWorld2D &world = scene->getPhysicsSpace().getWorld2D();
  this->physics = &world;
  this->controller.attach(world, *this->body);

  AssetScope &assets = scene->getAssets();

  if (TextureAtlas *atlas =
          assets.load<TextureAtlas>("atlases/Gameplay0/index.json")) {
    if (const Subtexture *frame = atlas->get("collectables/goldberry/idle00"))
      this->goldenBerryFrame = *frame;
  }

  this->hair = std::make_unique<PlayerHair>(assets);

  Animation *idle = assets.load<Animation>("animation/player/idle.json");
  Animation *tired = assets.load<Animation>("animation/player/tired.json");
  Animation *lookup = assets.load<Animation>("animation/player/lookup.json");
  Animation *run = assets.load<Animation>("animation/player/runFast.json");
  Animation *push = assets.load<Animation>("animation/player/push.json");
  Animation *jumpSlow =
      assets.load<Animation>("animation/player/jumpSlow.json");
  Animation *jumpFast =
      assets.load<Animation>("animation/player/jumpFast.json");
  Animation *fallSlow =
      assets.load<Animation>("animation/player/fallSlow.json");
  Animation *fallFast =
      assets.load<Animation>("animation/player/fallFast.json");
  Animation *dash = assets.load<Animation>("animation/player/dash.json");
  Animation *wallSlide =
      assets.load<Animation>("animation/player/wallSlide.json");
  Animation *climbUp = assets.load<Animation>("animation/player/climbUp.json");
  Animation *dangling =
      assets.load<Animation>("animation/player/dangling.json");
  Animation *duck = assets.load<Animation>("animation/player/duck.json");

  this->animator.addState({"idle", idle});
  this->animator.addState({"tired", tired});
  this->animator.addState({"lookup", lookup});
  this->animator.addState({"run", run});
  this->animator.addState({"push", push});
  this->animator.addState({"jumpSlow", jumpSlow});
  this->animator.addState({"jumpFast", jumpFast});
  this->animator.addState({"fallSlow", fallSlow});
  this->animator.addState({"fallFast", fallFast});
  this->animator.addState({"dash", dash});
  this->animator.addState({"wallSlide", wallSlide});
  this->animator.addState({"climbUp", climbUp});
  this->animator.addState({"dangling", dangling});
  this->animator.addState({"duck", duck});

  // dash 与起跳转换必须放在最前，避免被同帧移动/抬头转换抢先
  this->animator.addTransition(
      {"", "dash", {{"dash", AnimationConditionOp::TRIGGER}}});
  this->animator.addTransition(
      {"",
       "jumpFast",
       {{"jump", AnimationConditionOp::TRIGGER},
        {"fastJump", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"",
       "jumpSlow",
       {{"jump", AnimationConditionOp::TRIGGER},
        {"fastJump", AnimationConditionOp::BOOL_FALSE}}});

  auto addDuckEntry = [this](const std::string &from) {
    this->animator.addTransition(
        {from, "duck", {{"ducking", AnimationConditionOp::BOOL_TRUE}}});
  };
  addDuckEntry("idle");
  addDuckEntry("lookup");
  addDuckEntry("run");
  addDuckEntry("push");
  addDuckEntry("jumpSlow");
  addDuckEntry("jumpFast");
  addDuckEntry("fallSlow");
  addDuckEntry("fallFast");
  addDuckEntry("wallSlide");
  addDuckEntry("climbUp");
  addDuckEntry("dangling");

  // 抓墙静止且下半身前方无墙时切到 dangling；必须优先于通用下落转换
  auto addDanglingEntry = [this](const std::string &from) {
    this->animator.addTransition(
        {from, "dangling", {{"dangling", AnimationConditionOp::BOOL_TRUE}}});
  };
  addDanglingEntry("idle");
  addDanglingEntry("run");
  addDanglingEntry("push");
  addDanglingEntry("lookup");
  addDanglingEntry("jumpSlow");
  addDanglingEntry("jumpFast");
  addDanglingEntry("fallSlow");
  addDanglingEntry("fallFast");
  addDanglingEntry("dash");
  addDanglingEntry("wallSlide");
  addDanglingEntry("climbUp");

  // 扒墙下滑优先于起跳/下落动画，但低于 dash 和起跳触发器
  auto addWallSlideEntry = [this](const std::string &from) {
    this->animator.addTransition(
        {from,
         "wallSlide",
         {{"wallSliding", AnimationConditionOp::BOOL_TRUE}}});
  };
  addWallSlideEntry("idle");
  addWallSlideEntry("run");
  addWallSlideEntry("push");
  addWallSlideEntry("lookup");
  addWallSlideEntry("jumpSlow");
  addWallSlideEntry("jumpFast");
  addWallSlideEntry("fallSlow");
  addWallSlideEntry("fallFast");
  addWallSlideEntry("dash");
  addWallSlideEntry("dangling");

  auto addClimbUpEntry = [this](const std::string &from) {
    this->animator.addTransition(
        {from, "climbUp", {{"climbingUp", AnimationConditionOp::BOOL_TRUE}}});
  };
  addClimbUpEntry("idle");
  addClimbUpEntry("run");
  addClimbUpEntry("push");
  addClimbUpEntry("lookup");
  addClimbUpEntry("jumpSlow");
  addClimbUpEntry("jumpFast");
  addClimbUpEntry("fallSlow");
  addClimbUpEntry("fallFast");
  addClimbUpEntry("dash");
  addClimbUpEntry("wallSlide");
  addClimbUpEntry("dangling");

  auto addClimbUpExit = [this](const std::string &to,
                               std::vector<AnimationCondition> conditions) {
    conditions.push_back({"climbingUp", AnimationConditionOp::BOOL_FALSE});
    this->animator.addTransition({"climbUp", to, std::move(conditions)});
  };
  addClimbUpExit("wallSlide",
                 {{"wallSliding", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("push", {{"pushing", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("run", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                         {"moving", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("lookup", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                            {"moving", AnimationConditionOp::BOOL_FALSE},
                            {"lookUp", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("idle", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                          {"moving", AnimationConditionOp::BOOL_FALSE},
                          {"lookUp", AnimationConditionOp::BOOL_FALSE}});
  addClimbUpExit("fallFast", {{"falling", AnimationConditionOp::BOOL_TRUE},
                              {"fastJump", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("jumpFast", {{"grounded", AnimationConditionOp::BOOL_FALSE},
                              {"falling", AnimationConditionOp::BOOL_FALSE},
                              {"fastJump", AnimationConditionOp::BOOL_TRUE}});
  addClimbUpExit("jumpSlow", {{"grounded", AnimationConditionOp::BOOL_FALSE},
                              {"falling", AnimationConditionOp::BOOL_FALSE}});

  auto addDuckExit = [this](const std::string &to,
                            std::vector<AnimationCondition> conditions) {
    conditions.push_back({"ducking", AnimationConditionOp::BOOL_FALSE});
    this->animator.addTransition({"duck", to, std::move(conditions)});
  };

  addDuckExit("wallSlide", {{"wallSliding", AnimationConditionOp::BOOL_TRUE}});
  addDuckExit("fallFast", {{"falling", AnimationConditionOp::BOOL_TRUE},
                           {"fastJump", AnimationConditionOp::BOOL_TRUE}});
  addDuckExit("fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}});
  addDuckExit("push", {{"pushing", AnimationConditionOp::BOOL_TRUE}});
  addDuckExit("run", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                      {"moving", AnimationConditionOp::BOOL_TRUE}});
  addDuckExit("lookup", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                         {"moving", AnimationConditionOp::BOOL_FALSE},
                         {"lookUp", AnimationConditionOp::BOOL_TRUE}});
  addDuckExit("idle", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                       {"moving", AnimationConditionOp::BOOL_FALSE},
                       {"lookUp", AnimationConditionOp::BOOL_FALSE}});

  this->animator.addTransition(
      {"jumpSlow",
       "jumpFast",
       {{"fastJump", AnimationConditionOp::BOOL_TRUE},
        {"falling", AnimationConditionOp::BOOL_FALSE}}});
  this->animator.addTransition(
      {"jumpFast", "fallFast", {{"falling", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"jumpSlow", "fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"fallSlow",
       "fallFast",
       {{"fastJump", AnimationConditionOp::BOOL_TRUE}}});

  auto addLandingTransitions = [this](const std::string &from) {
    this->animator.addTransition(
        {from, "push", {{"pushing", AnimationConditionOp::BOOL_TRUE}}});
    this->animator.addTransition(
        {from,
         "run",
         {{"grounded", AnimationConditionOp::BOOL_TRUE},
          {"moving", AnimationConditionOp::BOOL_TRUE}}});
    this->animator.addTransition(
        {from,
         "lookup",
         {{"grounded", AnimationConditionOp::BOOL_TRUE},
          {"moving", AnimationConditionOp::BOOL_FALSE},
          {"lookUp", AnimationConditionOp::BOOL_TRUE}}});
    this->animator.addTransition(
        {from,
         "idle",
         {{"grounded", AnimationConditionOp::BOOL_TRUE},
          {"moving", AnimationConditionOp::BOOL_FALSE},
          {"lookUp", AnimationConditionOp::BOOL_FALSE}}});
  };

  addLandingTransitions("jumpSlow");
  addLandingTransitions("jumpFast");
  addLandingTransitions("fallSlow");
  addLandingTransitions("fallFast");
  addLandingTransitions("wallSlide");
  addLandingTransitions("dangling");
  this->animator.addTransition(
      {"wallSlide",
       "fallSlow",
       {{"falling", AnimationConditionOp::BOOL_TRUE},
        {"wallSliding", AnimationConditionOp::BOOL_FALSE}}});
  this->animator.addTransition(
      {"dangling",
       "fallSlow",
       {{"falling", AnimationConditionOp::BOOL_TRUE},
        {"dangling", AnimationConditionOp::BOOL_FALSE}}});

  this->animator.addTransition(
      {"wallSlide",
       "jumpFast",
       {{"grounded", AnimationConditionOp::BOOL_FALSE},
        {"falling", AnimationConditionOp::BOOL_FALSE},
        {"fastJump", AnimationConditionOp::BOOL_TRUE},
        {"wallSliding", AnimationConditionOp::BOOL_FALSE}}});
  this->animator.addTransition(
      {"wallSlide",
       "jumpSlow",
       {{"grounded", AnimationConditionOp::BOOL_FALSE},
        {"falling", AnimationConditionOp::BOOL_FALSE},
        {"wallSliding", AnimationConditionOp::BOOL_FALSE}}});
  this->animator.addTransition(
      {"dangling",
       "jumpFast",
       {{"grounded", AnimationConditionOp::BOOL_FALSE},
        {"falling", AnimationConditionOp::BOOL_FALSE},
        {"fastJump", AnimationConditionOp::BOOL_TRUE},
        {"dangling", AnimationConditionOp::BOOL_FALSE}}});
  this->animator.addTransition(
      {"dangling",
       "jumpSlow",
       {{"grounded", AnimationConditionOp::BOOL_FALSE},
        {"falling", AnimationConditionOp::BOOL_FALSE},
        {"dangling", AnimationConditionOp::BOOL_FALSE}}});

  this->animator.addTransition(
      {"idle", "fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"idle", "push", {{"pushing", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"idle", "run", {{"moving", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"idle", "lookup", {{"lookUp", AnimationConditionOp::BOOL_TRUE}}});

  this->animator.addTransition(
      {"run", "fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"run", "push", {{"pushing", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition({"run",
                                "lookup",
                                {{"moving", AnimationConditionOp::BOOL_FALSE},
                                 {"lookUp", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"run",
       "idle",
       {{"moving", AnimationConditionOp::BOOL_FALSE},
        {"lookUp", AnimationConditionOp::BOOL_FALSE}}});

  this->animator.addTransition(
      {"lookup", "fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"lookup", "push", {{"pushing", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"lookup", "run", {{"moving", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"lookup",
       "idle",
       {{"moving", AnimationConditionOp::BOOL_FALSE},
        {"lookUp", AnimationConditionOp::BOOL_FALSE}}});

  this->animator.addTransition(
      {"push", "fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"push",
       "run",
       {{"grounded", AnimationConditionOp::BOOL_TRUE},
        {"moving", AnimationConditionOp::BOOL_TRUE},
        {"pushing", AnimationConditionOp::BOOL_FALSE}}});
  this->animator.addTransition({"push",
                                "lookup",
                                {{"grounded", AnimationConditionOp::BOOL_TRUE},
                                 {"moving", AnimationConditionOp::BOOL_FALSE},
                                 {"lookUp", AnimationConditionOp::BOOL_TRUE}}});
  this->animator.addTransition(
      {"push",
       "idle",
       {{"grounded", AnimationConditionOp::BOOL_TRUE},
        {"moving", AnimationConditionOp::BOOL_FALSE},
        {"lookUp", AnimationConditionOp::BOOL_FALSE}}});

  this->animator.addTransition(
      {"dash",
       "duck",
       {{"dashing", AnimationConditionOp::BOOL_FALSE},
        {"ducking", AnimationConditionOp::BOOL_TRUE}}});

  auto addDashExit = [this](const std::string &to,
                            std::vector<AnimationCondition> conditions) {
    conditions.push_back({"dashing", AnimationConditionOp::BOOL_FALSE});
    this->animator.addTransition({"dash", to, std::move(conditions)});
  };

  addDashExit("push", {{"pushing", AnimationConditionOp::BOOL_TRUE}});
  addDashExit("run", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                      {"moving", AnimationConditionOp::BOOL_TRUE}});
  addDashExit("lookup", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                         {"moving", AnimationConditionOp::BOOL_FALSE},
                         {"lookUp", AnimationConditionOp::BOOL_TRUE}});
  addDashExit("idle", {{"grounded", AnimationConditionOp::BOOL_TRUE},
                       {"moving", AnimationConditionOp::BOOL_FALSE},
                       {"lookUp", AnimationConditionOp::BOOL_FALSE}});
  addDashExit("fallFast", {{"falling", AnimationConditionOp::BOOL_TRUE},
                           {"fastJump", AnimationConditionOp::BOOL_TRUE}});
  addDashExit("fallSlow", {{"falling", AnimationConditionOp::BOOL_TRUE}});
  addDashExit("jumpFast", {{"grounded", AnimationConditionOp::BOOL_FALSE},
                           {"falling", AnimationConditionOp::BOOL_FALSE},
                           {"fastJump", AnimationConditionOp::BOOL_TRUE}});
  addDashExit("jumpSlow", {{"grounded", AnimationConditionOp::BOOL_FALSE},
                           {"falling", AnimationConditionOp::BOOL_FALSE}});

  this->animator.setInitialState("idle");
}

void Player::bind(InputContext &inputContext) {
  Action right;
  right.set(ActionType::PRESS, [this]() { this->input.setRight(true); })
      .set(ActionType::RELEASE, [this]() { this->input.setRight(false); });

  Action left;
  left.set(ActionType::PRESS, [this]() { this->input.setLeft(true); })
      .set(ActionType::RELEASE, [this]() { this->input.setLeft(false); });

  Action up;
  up.set(ActionType::PRESS, [this]() {
      this->input.setUp(true);
    }).set(ActionType::RELEASE, [this]() { this->input.setUp(false); });

  Action jump;
  jump.set(ActionType::PRESS,
           [this]() {
             this->input.setJump(true);
             this->input.setJumpPressed(true);
           })
      .set(ActionType::RELEASE, [this]() { this->input.setJump(false); });

  Action down;
  down.set(ActionType::PRESS, [this]() { this->input.setDown(true); })
      .set(ActionType::RELEASE, [this]() { this->input.setDown(false); });

  Action grab;
  grab.set(ActionType::PRESS, [this]() { this->input.setGrab(true); })
      .set(ActionType::RELEASE, [this]() { this->input.setGrab(false); });

  Action dash;
  dash.set(ActionType::PRESS, [this]() { this->input.setDashPressed(true); });

  inputContext.getMapping().bind(KeyCode::KEY_RIGHT, right);
  inputContext.getMapping().bind(KeyCode::KEY_LEFT, left);
  inputContext.getMapping().bind(KeyCode::KEY_UP, up);
  inputContext.getMapping().bind(KeyCode::KEY_DOWN, down);
  inputContext.getMapping().bind(KeyCode::KEY_Z, grab);
  inputContext.getMapping().bind(KeyCode::KEY_C, jump);
  inputContext.getMapping().bind(KeyCode::KEY_X, dash);
}

void Player::update(float dt) {
  if (this->dead)
    return;

  this->onGround = this->controller.isGrounded() &&
                   this->controller.getVelocity().getY() >= 0.0f;
  this->updateTimers(dt);
  this->flash.update(dt);
  this->stateMachine.update(*this, dt);

  Body2D *wall = nullptr;
  PhysicsWorld2D *world = this->controller.getWorld();
  if (this->climbing && world != nullptr) {
    const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;
    QueryFilter2D filter;
    filter.exclude = this->body.get();
    ShapeCastHit2D hit;
    if (world->sweepBody(*this->body, {facing * 0.01f, 0.0f}, hit, filter))
      wall = hit.body;
  }
  this->controller.setExternalSupport(wall);

  this->updateScale(dt);
  this->updateAnimationParameters();
  this->animator.update(dt);
  this->strawberryTrail.update(this->getFoot() + Vec2{0.0f, -8.0f}, dt);
}

void Player::updateScale(float dt) {
  const float step = Player::SCALE_RECOVERY * dt;

  this->scale.setX(this->scale.getX() > 1.0f
                       ? std::max(1.0f, this->scale.getX() - step)
                       : std::min(1.0f, this->scale.getX() + step));
  this->scale.setY(this->scale.getY() > 1.0f
                       ? std::max(1.0f, this->scale.getY() - step)
                       : std::min(1.0f, this->scale.getY() + step));
}

void Player::lastUpdate(float dt) {
  if (this->dead)
    return;

  this->hair->updateColor(dt, this->dashes,
                          this->getAttribute().getMaxDashes());

  const Frame *base = this->animator.getCurrentFrame();

  if (base != nullptr) {
    const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

    const Vec2 pos = this->body->getBounds().min;
    const Vec2 size = this->body->getBoundsSize();
    const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;

    const Vec2 head{pos.getX() + size.getX() * .5f +
                        frame->getHairOffsetX() * facing,
                    pos.getY() + size.getY() - 9.0f * this->scale.getY() +
                        frame->getHairOffsetY()};

    this->hair->update(dt, head, facing > 0.0f);
    this->updateFrameSounds(*frame);
  }

  this->updateWallSlideSound();

  const float landingSpeed = this->controller.getLandingSpeed();
  if (landingSpeed <= 0.0f)
    return;

  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  EventManager *events = scene->getService<EventManager>();
  if (events == nullptr)
    return;

  events->emit(EntityLandEvent(*this, this->getFoot(), landingSpeed));
}

void Player::updateFrameSounds(const PlayerFrame &frame) {
  if (&frame == this->previousFrame)
    return;

  this->previousFrame = &frame;

  const std::string &state = this->animator.getCurrentState();
  const int index = frame.getIndex();
  const bool stepFrame = (state == "run" && (index == 0 || index == 6)) ||
                         (state == "push" && (index == 8 || index == 15));
  const bool handholdFrame = state == "climbUp" && index == 5;

  if (!stepFrame && !handholdFrame)
    return;

  Scene *scene = this->getScene();
  EventManager *events =
      scene != nullptr ? scene->getService<EventManager>() : nullptr;
  if (events == nullptr)
    return;

  if (handholdFrame) {
    events->emit(
        PlayerClimbEvent(PlayerClimbType::Handhold, this->getWallPoint()));
    return;
  }

  if (!this->onGround)
    return;

  const float halfWidth = this->body->getBoundsSize().getX() * 0.5f;
  events->emit(PlayerFootstepEvent(this->getFoot(), halfWidth));
}

void Player::updateWallSlideSound() {
  const bool active = this->animator.getCurrentState() == "wallSlide" &&
                      this->controller.getVelocity().getY() > 0.0f;
  if (active == this->wallSlideLoopActive)
    return;

  this->wallSlideLoopActive = active;

  Scene *scene = this->getScene();
  EventManager *events =
      scene != nullptr ? scene->getService<EventManager>() : nullptr;
  if (events == nullptr)
    return;

  events->emit(PlayerWallSlideSoundEvent(active));
}

void Player::present(float alpha) {
  const AABB2D bounds = this->body->getBounds();
  this->renderPosition = this->body->getRenderPosition(alpha) +
                         (bounds.min - this->body->getPosition());

  this->light.position =
      this->getRenderFoot() +
      Vec2{0.0f, this->isDucking() ? -3.0f : -8.0f};

  const Frame *base = this->animator.getCurrentFrame();
  if (base == nullptr)
    return;

  const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

  const Vec2 size = this->body->getBoundsSize();
  const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;
  const Vec2 head{this->renderPosition.getX() + size.getX() * .5f +
                      frame->getHairOffsetX() * facing,
                  this->renderPosition.getY() + size.getY() -
                      9.0f * this->scale.getY() + frame->getHairOffsetY()};

  this->hair->present(alpha, head, facing > 0.0f);
}

PlayerSnapshot Player::captureSnapshot() const {
  PlayerSnapshot snapshot;

  const AABB2D bounds = this->body->getBounds();
  snapshot.position = bounds.min;
  snapshot.bodySize = this->body->getBoundsSize();
  snapshot.scale = this->scale;
  snapshot.facing = this->direction == Direction::LEFT ? -1 : 1;

  const Frame *base = this->animator.getCurrentFrame();
  if (base != nullptr)
    snapshot.frame = static_cast<const PlayerFrame *>(base)->getSubtexture();

  if (this->hair != nullptr)
    this->hair->capture(snapshot);

  return snapshot;
}

void Player::draw(Canvas2D &canvas) {
  const Frame *base = this->animator.getCurrentFrame();
  if (base == nullptr)
    return;

  const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

  const Vec2 &pos = this->renderPosition;
  const Vec2 size = this->getBody()->getBoundsSize();

  const int depth = static_cast<int>(GameDepth::Player);

  this->hair->draw(canvas, depth, std::fabs(this->scale.getX()));

  Subtexture subtexture = frame->getSubtexture();

  const float canvasX =
      pos.getX() + (size.getX() - subtexture.getSourceWidth()) * .5f;
  const float canvasY =
      pos.getY() + (size.getY() - subtexture.getSourceHeight());

  const float scaleX =
      (this->direction == Direction::LEFT ? -1.0f : 1.0f) * this->scale.getX();
  const float scaleY = this->scale.getY();

  if (scaleX != 1.0f || scaleY != 1.0f) {
    const float centerX =
        std::floor(canvasX + subtexture.getSourceWidth() * .5f);
    const float anchorY = canvasY + subtexture.getSourceHeight();
    canvas.push(centerX * (1.0f - scaleX), anchorY * (1.0f - scaleY), scaleX,
                scaleY);
  }

  const Color color = this->flash.getColor(this->isTired());
  canvas.draw(subtexture, canvasX, canvasY, color, depth);

  if (scaleX != 1.0f || scaleY != 1.0f)
    canvas.pop();

  if (this->carryingGoldenBerry && !this->goldenBerryFrame.isEmpty()) {
    const float side = this->direction == Direction::LEFT ? -1.0f : 1.0f;
    const float goldenX =
        pos.getX() + side * 12.0f -
        this->goldenBerryFrame.getSourceWidth() * 0.5f;
    const float goldenY =
        pos.getY() - 14.0f - this->goldenBerryFrame.getSourceHeight() * 0.5f;
    canvas.draw(this->goldenBerryFrame, goldenX, goldenY, Color::WHITE,
                depth - 1);
  }
}

void Player::setAnimationBool(const std::string &name, bool value) {
  this->animator.setBool(name, value);
}

void Player::setAnimationFloat(const std::string &name, float value) {
  this->animator.setFloat(name, value);
}

void Player::setAnimationTrigger(const std::string &name) {
  this->animator.setTrigger(name);
}

void Player::playAnimation(const std::string &name) {
  this->animator.playState(name);
}

bool Player::isBlocked(const Vec2 &direction) const {
  return this->isBlocked(direction, 0.01f);
}

bool Player::isBlocked(const Vec2 &direction, float distance) const {
  if (this->physics == nullptr)
    return false;

  const float length = direction.length();
  if (length <= 0.0f || distance <= 0.0f)
    return false;

  QueryFilter2D filter;
  filter.exclude = this->body.get();

  ShapeCastHit2D hit;
  return this->physics->sweepBody(*this->body, direction * (distance / length),
                                  hit, filter);
}

bool Player::isBlockedAtOffset(const Vec2 &offset) const {
  if (this->physics == nullptr)
    return false;

  QueryFilter2D filter;
  filter.mask = this->body->getFilter().mask;
  filter.exclude = this->body.get();

  Transform2D bodyTransform = this->body->getTransform();
  bodyTransform.translate(offset);

  for (const Collider2D &collider : this->body->getColliders()) {
    if (collider.getShape() == nullptr)
      continue;

    const Transform2D transform = collider.getWorldTransform(bodyTransform);
    if (!this->physics->overlap(*collider.getShape(), transform, filter)
             .empty())
      return true;
  }

  return false;
}

bool Player::isSolidAt(const Vec2 &point) const {
  if (this->physics == nullptr)
    return false;

  return this->physics->isSolidAt(point);
}

void Player::setLevelBounds(const Vec2 &min, const Vec2 &max) {
  this->levelBoundsMin = min;
  this->levelBoundsMax = max;
  this->hasLevelBounds = true;
}

bool Player::isWithinClimbBounds(int direction) const {
  if (!this->hasLevelBounds)
    return true;

  const AABB2D bounds = this->body->getBounds();
  const float offset =
      static_cast<float>(direction) * Player::CLIMB_BOUNDS_CHECK_DIST;

  return bounds.min.getX() + offset >= this->levelBoundsMin.getX() &&
         bounds.max.getX() + offset < this->levelBoundsMax.getX();
}

void Player::setDucking(bool value) {
  if (this->ducking == value)
    return;

  this->ducking = value;
  const float height =
      this->ducking ? Player::DUCK_BODY_HEIGHT : Player::BODY_HEIGHT;

  this->body->clearColliders();
  this->body->addBoxColliderFromTopLeft({Player::BODY_WIDTH, height},
                                        {0.0f, Player::BODY_HEIGHT - height});
}

bool Player::canUnduck() const {
  if (!this->ducking)
    return true;

  if (this->physics == nullptr)
    return false;

  // 只检查下蹲碰撞体上方多出的头部空间，避免把脚底或贴着的墙误判为阻挡
  const float halfWidth = Player::BODY_WIDTH * .5f - Player::UNDUCK_CHECK_INSET;
  const float halfHeight =
      (Player::BODY_HEIGHT - Player::DUCK_BODY_HEIGHT) * .5f -
      Player::UNDUCK_CHECK_INSET;
  const BoxShape2D shape{Vec2{halfWidth, halfHeight}};
  const Vec2 center{this->body->getPosition().getX() + Player::BODY_WIDTH * .5f,
                    this->body->getPosition().getY() +
                        (Player::BODY_HEIGHT - Player::DUCK_BODY_HEIGHT) * .5f};

  QueryFilter2D filter;
  filter.mask = this->body->getFilter().mask;
  filter.exclude = this->body.get();

  return this->physics->overlap(shape, Transform2D(center), filter).empty();
}

bool Player::canUseDash() const {
  return this->dashes > 0 && this->dashCooldownTimer <= 0.0f;
}

bool Player::isDashing() const {
  return this->animator.getCurrentState() == "dash";
}

bool Player::hasDashBuffered() const { return this->dashBufferTimer > 0.0f; }

void Player::consumeDashBuffer() { this->dashBufferTimer = 0.0f; }

void Player::consumeDash() {
  if (this->dashes > 0)
    this->dashes--;
}

void Player::setDashCooldownTimer(float value) {
  this->dashCooldownTimer = value;
}

void Player::setDashRefillCooldownTimer(float value) {
  this->dashRefillCooldownTimer = value;
}

void Player::refillDash() {
  this->dashes = this->getAttribute().getMaxDashes();
}

bool Player::useRefill(bool twoDashes) {
  const int target = twoDashes ? 2 : this->getAttribute().getMaxDashes();
  if (this->dashes >= target && this->stamina >= 20.0f)
    return false;

  this->dashes = target;
  this->refillStamina();
  return true;
}

void Player::superBounce(float fromY) {
  if (this->dead)
    return;

  const Vec2 size = this->body->getBoundsSize();
  this->body->setPosition(
      {this->body->getPosition().getX(), fromY - size.getY()});
  this->refillDash();
  this->refillStamina();
  this->jumpGraceTimer = 0.0f;
  this->resetWallSlideTimer();
  this->setScale({0.5f, 1.5f});
  this->controller.getVelocity() = {0.0f, -185.0f};
  this->varJumpTimer = 0.2f;
  this->varJumpSpeed = -185.0f;
  this->autoJump = true;
  this->stateMachine.change(*this, std::make_unique<PlayerNormalState>());
  this->playAnimation("jump");
}

Vec2 Player::getCameraFocus() const {
  Vec2 focus = this->getFoot();
  if (this->cameraAnchorLerp.getX() == 0.0f &&
      this->cameraAnchorLerp.getY() == 0.0f)
    return focus;

  const auto lerp = [](float from, float to, float amount) {
    return from + (to - from) * amount;
  };

  if (this->cameraAnchorIgnoreX && !this->cameraAnchorIgnoreY)
    focus.setY(lerp(focus.getY(), this->cameraAnchor.getY(),
                    this->cameraAnchorLerp.getY()));
  else if (!this->cameraAnchorIgnoreX && this->cameraAnchorIgnoreY)
    focus.setX(lerp(focus.getX(), this->cameraAnchor.getX(),
                    this->cameraAnchorLerp.getX()));
  else if (this->cameraAnchorLerp.getX() == this->cameraAnchorLerp.getY()) {
    const float amount = this->cameraAnchorLerp.getX();
    focus = {lerp(focus.getX(), this->cameraAnchor.getX(), amount),
             lerp(focus.getY(), this->cameraAnchor.getY(), amount)};
  } else {
    focus = {lerp(focus.getX(), this->cameraAnchor.getX(),
                  this->cameraAnchorLerp.getX()),
             lerp(focus.getY(), this->cameraAnchor.getY(),
                  this->cameraAnchorLerp.getY())};
  }

  return focus;
}

void Player::setCameraAnchor(const Vec2 &anchor, const Vec2 &lerp,
                             bool ignoreX, bool ignoreY) {
  this->cameraAnchor = anchor;
  this->cameraAnchorLerp = lerp;
  this->cameraAnchorIgnoreX = ignoreX;
  this->cameraAnchorIgnoreY = ignoreY;
}

void Player::clearCameraAnchor() {
  this->cameraAnchor = {};
  this->cameraAnchorLerp = {};
  this->cameraAnchorIgnoreX = false;
  this->cameraAnchorIgnoreY = false;
}

void Player::onTransition() {
  this->jumpGraceTimer = 0.0f;
  this->jumpBufferTimer = 0.0f;
  this->dashBufferTimer = 0.0f;
  this->varJumpTimer = 0.0f;
  this->autoJump = false;
  this->controller.setExternalSupport(nullptr);
  this->controller.clearSupportVelocity();
  this->resetWallSlideTimer();
  this->wallSlideDir = 0;
  this->climbHopDir = 0;
  this->forceMoveDir = 0;
  this->forceMoveTimer = 0.0f;
  this->clearCameraAnchor();
  this->strawberryTrail.clear();

  this->refillDash();
  this->refillStamina();
  this->input.consumeJumpPressed();
  this->input.consumeDashPressed();
}

void Player::beforeUpTransition() {
  const PlayerAttribute &attribute = this->getAttribute();
  Vec2 &velocity = this->controller.getVelocity();

  velocity.setX(0.0f);
  velocity.setY(-attribute.getJumpSpeed());
  this->varJumpSpeed = velocity.getY();
  this->varJumpTimer = attribute.getVarJumpTime();
  this->autoJump = true;
  this->dashCooldownTimer = attribute.getDashCooldown();

  this->stateMachine.change(*this, std::make_unique<PlayerNormalState>());
}

bool Player::hasJumpBuffered() const { return this->jumpBufferTimer > 0.0f; }

void Player::consumeJumpBuffer() { this->jumpBufferTimer = 0.0f; }

void Player::consumeStamina(float amount) {
  if (amount <= 0.0f)
    return;

  this->stamina = std::max(0.0f, this->stamina - amount);
}

void Player::refillStamina() {
  this->stamina = this->getAttribute().getClimbMaxStamina();
}

bool Player::isTired() const {
  return this->stamina < this->getAttribute().getClimbTiredThreshold();
}

void Player::updateTimers(float dt) {
  const PlayerAttribute &attribute = this->getAttribute();

  if (this->input.consumeJumpPressed())
    this->jumpBufferTimer = attribute.getJumpBufferTime();
  else if (this->jumpBufferTimer > 0.0f)
    this->jumpBufferTimer -= dt;

  if (this->onGround) {
    this->autoJump = false;
    this->jumpGraceTimer = attribute.getJumpGraceTime();
  } else if (this->jumpGraceTimer > 0.0f)
    this->jumpGraceTimer -= dt;

  if (this->input.consumeDashPressed())
    this->dashBufferTimer = attribute.getDashBufferTime();
  else if (this->dashBufferTimer > 0.0f)
    this->dashBufferTimer -= dt;

  if (this->dashCooldownTimer > 0.0f)
    this->dashCooldownTimer -= dt;

  if (this->dashRefillCooldownTimer > 0.0f)
    this->dashRefillCooldownTimer -= dt;
  else if (this->onGround && this->dashes < attribute.getMaxDashes())
    this->dashes = attribute.getMaxDashes();

  if (this->wallSlideDir != 0) {
    this->wallSlideTimer = std::max(0.0f, this->wallSlideTimer - dt);
    this->wallSlideDir = 0;
  }

  if (this->forceMoveTimer > 0.0f)
    this->forceMoveTimer -= dt;

  if (this->onGround)
    this->resetWallSlideTimer();

  if (this->onGround)
    this->refillStamina();
}

void Player::resetWallSlideTimer() {
  this->wallSlideTimer = this->getAttribute().getWallSlideTime();
}

void Player::updateAnimationParameters() {
  const PlayerAttribute &attribute = this->getAttribute();
  const bool grounded = this->onGround;
  const Vec2 &velocity = this->controller.getVelocity();

  if (grounded)
    this->fastJump = false;

  if (velocity.getY() < 0.0f &&
      std::fabs(velocity.getX()) > attribute.getMoveSpeed())
    this->fastJump = true;
  else if (!grounded && velocity.getY() >= attribute.getMaxFallSpeed())
    this->fastJump = true;

  const float inputX = static_cast<float>(this->getMoveX());
  const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;
  const bool animationGrounded = grounded && !this->climbing;
  const bool pushing =
      animationGrounded && inputX != 0.0f && this->isBlocked({inputX, 0.0f});
  const bool moving = inputX != 0.0f;
  const bool falling = !grounded && velocity.getY() >= 0.0f;
  const bool climbingUp = this->climbing && this->climbMove < 0;
  const bool dangling = this->climbing && this->climbMove == 0 &&
                        !this->isBlockedAtOffset({facing, 6.0f});
  const bool wallSliding =
      (!grounded && this->wallSlideDir != 0) ||
      (this->climbing && this->climbMove >= 0 && !dangling);

  this->animator.setBool("moving", moving);
  this->animator.setBool("pushing", pushing);
  this->animator.setBool("lookUp",
                         animationGrounded && this->input.getUp() && !pushing);
  this->animator.setBool("grounded", animationGrounded);
  this->animator.setBool("falling", falling);
  this->animator.setBool("fastJump", this->fastJump);
  this->animator.setBool("climbingUp", climbingUp);
  this->animator.setBool("dangling", dangling);
  this->animator.setBool("wallSliding", wallSliding);
  this->animator.setBool("ducking", this->ducking);
}

Direction Player::getDirection() const { return this->direction; }

void Player::setDirection(Direction direction) { this->direction = direction; }

int Player::getMoveX() const {
  if (this->forceMoveTimer > 0.0f)
    return this->forceMoveDir;

  const int left = this->input.getLeft() ? 1 : 0;
  const int right = this->input.getRight() ? 1 : 0;
  return right - left;
}

PlayerInput &Player::getInput() { return this->input; }

Vec2 Player::getCenter() const {
  const AABB2D bounds = this->body->getBounds();

  return {(bounds.min.getX() + bounds.max.getX()) * .5f,
          (bounds.min.getY() + bounds.max.getY()) * .5f};
}

Vec2 Player::getWallPoint() const {
  const AABB2D bounds = this->body->getBounds();
  const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;

  return {facing > 0.0f ? bounds.max.getX() + 1.0f
                        : bounds.min.getX() - 1.0f,
          (bounds.min.getY() + bounds.max.getY()) * .5f};
}

Vec2 Player::getFoot() const {
  const AABB2D bounds = this->body->getBounds();

  return {(bounds.min.getX() + bounds.max.getX()) * .5f, bounds.max.getY()};
}

Vec2 Player::getRenderFoot() const {
  const Vec2 size = this->body->getBoundsSize();

  return {this->renderPosition.getX() + size.getX() * 0.5f,
          this->renderPosition.getY() + size.getY()};
}

void Player::setFootX(float x) {
  const Vec2 size = this->body->getBoundsSize();
  this->body->setPosition(
      {x - size.getX() * .5f, this->body->getPosition().getY()});
  this->body->resetInterpolation();
  this->controller.getVelocity().setX(0.0f);
}

script::Task Player::walkTo(float targetX, bool exact) {
  const float startX = this->getFoot().getX();
  const float distance = targetX - startX;
  if (std::fabs(distance) < .5f)
    co_return;

  const int direction = distance > 0.0f ? 1 : -1;
  const float speed = std::max(this->getAttribute().getMoveSpeed(), 1.0f);
  const float duration = std::fabs(distance) / speed + .5f;

  this->setDirection(direction > 0 ? Direction::RIGHT : Direction::LEFT);
  this->forceMove(direction, duration);

  co_await script::waitUntil([this, targetX, direction] {
    const float x = this->getFoot().getX();
    if (direction > 0 ? x >= targetX : x <= targetX)
      return true;

    // 水平速度已被物理清零且前方被挡住，说明走不过去
    const bool blocked =
        this->isBlocked({static_cast<float>(direction), 0.0f}, .1f) &&
        this->controller.getVelocity().getX() == 0.0f;
    return blocked || !this->isForcingMove();
  });

  this->forceMove(0, 0.0f);
  if (this->controller.getVelocity().getX() * static_cast<float>(direction) >
      0.0f)
    this->controller.getVelocity().setX(0.0f);

  if (exact)
    this->setFootX(targetX);
}

} // namespace celeste::game
