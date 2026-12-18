#include "game/entity/player.h"

#include "engine/asset/asset.h"
#include "engine/event/entity_land.h"
#include "engine/event/event_manager.h"
#include "engine/input/action.h"
#include "engine/input/controller.h"
#include "engine/physics/physics.h"
#include "engine/scenes/scene.h"
#include "game/asset/player_animation.h"
#include "game/entity/player_state.h"
#include "game/render/depth.h"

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

void PlayerHair::draw(Paint &paint, int depth) const {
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

    const float width = texture->getWidth() * scale;
    const float height = texture->getHeight() * scale;
    const Vec2 &node = this->displayNodes[i];
    const bool flip = i == 0 && !this->facingRight;

    if (flip) {
      const float centerX = std::floor(node.getX());
      paint.push(centerX * 2.0f, 0.0f, -1.0f, 1.0f);
    }

    paint.draw(texture->getId(), node.getX() - width * .5f,
               node.getY() - height * .5f, width, height, .675f, .196f, .196f,
               1.0f, depth);

    if (flip)
      paint.pop();
  }
}

Player::Player() {
  this->body->getCollider().setSize({8.0f, 11.0f});
  this->body->setMode(BodyMode::DYNAMIC);
  this->body->setSolid(true);
  this->body->setPosition({this->getX(), this->getY()});
  this->renderPosition = this->body->getPosition();

  this->attribute->setMoveSpeed(90.0f);
  this->attribute->setJumpSpeed(105.0f);

  this->stateMachine.change(*this, std::make_unique<PlayerNormalState>());
}

void Player::onAttach() {
  Scene *scene = this->getScene();
  if (scene == nullptr)
    return;

  AssetManager *assets = scene->getService<AssetManager>();
  if (assets == nullptr)
    return;

  this->events = scene->getService<EventManager>();
  this->physics = scene->getService<Physics2D>();

  this->hair = std::make_unique<PlayerHair>(*assets);

  PlayerAnimation *idle =
      assets->get<PlayerAnimation>("animation/player/idle.json");
  PlayerAnimation *lookup =
      assets->get<PlayerAnimation>("animation/player/lookup.json");
  PlayerAnimation *run =
      assets->get<PlayerAnimation>("animation/player/runFast.json");
  PlayerAnimation *push =
      assets->get<PlayerAnimation>("animation/player/push.json");
  PlayerAnimation *jumpSlow =
      assets->get<PlayerAnimation>("animation/player/jumpSlow.json");
  PlayerAnimation *jumpFast =
      assets->get<PlayerAnimation>("animation/player/jumpFast.json");
  PlayerAnimation *fallSlow =
      assets->get<PlayerAnimation>("animation/player/fallSlow.json");
  PlayerAnimation *fallFast =
      assets->get<PlayerAnimation>("animation/player/fallFast.json");

  this->animator.addState({"idle", idle});
  this->animator.addState({"lookup", lookup});
  this->animator.addState({"run", run});
  this->animator.addState({"push", push});
  this->animator.addState({"jumpSlow", jumpSlow});
  this->animator.addState({"jumpFast", jumpFast});
  this->animator.addState({"fallSlow", fallSlow});
  this->animator.addState({"fallFast", fallFast});

  // 起跳转换必须放在最前，避免被同帧移动/抬头转换抢先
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
  this->animator.addTransition(
      {"push",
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
  this->animator.setInitialState("idle");
}

void Player::bind(InputController &inputController) {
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

  inputController.getMapping().bind(KeyCode::KEY_RIGHT, right);
  inputController.getMapping().bind(KeyCode::KEY_LEFT, left);
  inputController.getMapping().bind(KeyCode::KEY_UP, up);
  inputController.getMapping().bind(KeyCode::KEY_C, jump);
}

void Player::update(float dt) {
  this->stateMachine.update(*this, dt);
  this->animator.update(dt);
}

void Player::lastUpdate(float dt) {
  const Frame *base = this->animator.getCurrentFrame();

  if (base != nullptr) {
    const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

    const Vec2 &pos = this->body->getPosition();
    const Vec2 &size = this->body->getCollider().getSize();
    const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;

    const Vec2 head{pos.getX() + size.getX() * .5f +
                        frame->getHairOffsetX() * facing,
                    pos.getY() + size.getY() - 9.0f + frame->getHairOffsetY()};

    this->hair->update(dt, head, facing > 0.0f);
  }

  const float landingSpeed = this->body->getLandingSpeed();
  if (landingSpeed <= 0.0f || this->events == nullptr)
    return;

  this->events->emit(EntityLandEvent(*this, this->getFoot(), landingSpeed));
}

void Player::present(float alpha) {
  const Vec2 &previous = this->body->getPreviousPosition();
  const Vec2 &position = this->body->getPosition();

  this->renderPosition = previous + (position - previous) * alpha;

  const Frame *base = this->animator.getCurrentFrame();
  if (base == nullptr)
    return;

  const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

  const Vec2 &size = this->body->getCollider().getSize();
  const float facing = this->direction == Direction::LEFT ? -1.0f : 1.0f;
  const Vec2 head{this->renderPosition.getX() + size.getX() * .5f +
                      frame->getHairOffsetX() * facing,
                  this->renderPosition.getY() + size.getY() - 9.0f +
                      frame->getHairOffsetY()};

  this->hair->present(alpha, head, facing > 0.0f);
}

void Player::draw(Paint &paint) {
  const Frame *base = this->animator.getCurrentFrame();
  if (base == nullptr)
    return;

  const PlayerFrame *frame = static_cast<const PlayerFrame *>(base);

  const Vec2 &pos = this->renderPosition;
  const Vec2 &size = this->getBody()->getCollider().getSize();

  const int depth = static_cast<int>(GameDepth::Player);

  this->hair->draw(paint, depth);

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

  paint.draw(subtexture, canvasX, canvasY, 1.0f, 1.0f, 1.0f, 1.0f, depth);

  if (flipX)
    paint.pop();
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

bool Player::isBlocked(const Vec2 &direction) const {
  if (this->physics == nullptr)
    return false;

  return this->physics->isBlocked(*this->body, direction);
}

Direction Player::getDirection() const { return this->direction; }

void Player::setDirection(Direction direction) { this->direction = direction; }

PlayerInput &Player::getInput() { return this->input; }

Vec2 Player::getCenter() const {
  const Vec2 &pos = this->body->getPosition();
  const Vec2 size = this->body->getCollider().getSize();

  return {pos.getX() + size.getX() * .5f, pos.getY() + size.getY() * .5f};
}

Vec2 Player::getFoot() const {
  const Vec2 &position = this->body->getPosition();
  const Vec2 &size = this->body->getCollider().getSize();

  return {position.getX() + size.getX() * 0.5f, position.getY() + size.getY()};
}

Vec2 Player::getRenderFoot() const {
  const Vec2 &size = this->body->getCollider().getSize();

  return {this->renderPosition.getX() + size.getX() * 0.5f,
          this->renderPosition.getY() + size.getY()};
}
