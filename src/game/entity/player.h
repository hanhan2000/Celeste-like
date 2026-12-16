#pragma once

#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "engine/entity/attribute.h"
#include "engine/entity/entity.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"
#include "engine/render/paint.h"

#include "game/asset/player_animation.h"
#include "game/game.h"

#include <memory>

class PlayerHair {
private:
  static constexpr int NODE_COUNT = 4;

  Texture *hairTexture = nullptr;
  Texture *bangsTexture = nullptr;

  Vec2 nodes[NODE_COUNT];
  Vec2 previousNode[NODE_COUNT];

  bool facingRight = false;
  bool initialized = false;

public:
  explicit PlayerHair(AssetManager &assetManager);

  void update(float dt, const Vec2 &head, bool facingRight);

  void draw(Paint &paint, float alpha, const Vec2 &head,
            bool facingRight) const;
};

// 暂时定义到 Player.h 中，之后会迁移到 engine
enum Direction {
  UP,
  DOWN,
  LEFT,
  RIGHT,
  UP_RIGHT,
  UP_LEFT,
  DOWN_RIGHT,
  DOWN_LEFT,
  NONE,
};

class PlayerController {
private:
  bool right = false;
  bool left = false;
  bool up = false;
  bool down = false;
  bool jump = false;

public:
  bool getRight() { return this->right; }
  void setRight(bool triggle) { this->right = triggle; }

  bool getLeft() { return this->left; }
  void setLeft(bool triggle) { this->left = triggle; }

  bool getUp() { return this->up; }
  void setUp(bool triggle) { this->up = triggle; }

  bool getDown() { return this->down; }
  void setDown(bool triggle) { this->down = triggle; }

  bool getJump() { return this->jump; }
  void setJump(bool jump) { this->jump = jump; }
};

class Player : public SimpleEntity2D {
private:
  AssetManager &assetManager;

  Direction direction = Direction::NONE;

  PlayerController *controller = new PlayerController();

  float varJumpTimer = 0.0f;
  float jumpGraceTimer = 0.0f;
  float jumpBufferTimer = 0.0f;

  std::unique_ptr<PlayerHair> hair;

public:
  ~Player() override {}

  Player(AssetManager &assetManager) : assetManager(assetManager) {
    this->hair = std::make_unique<PlayerHair>(assetManager);

    EntityAnimationManager *animationManager = new EntityAnimationManager();

    animationManager->setAnimation(
        "idle",
        this->assetManager.get<PlayerAnimation>("animation/player/idle.json"));
    animationManager->setAnimation("lookup",
                                   this->assetManager.get<PlayerAnimation>(
                                       "animation/player/lookup.json"));
    animationManager->setAnimation("run",
                                   this->assetManager.get<PlayerAnimation>(
                                       "animation/player/runFast.json"));
    this->animationManager = animationManager;

    this->body->setSize({8.0f, 11.0f});
    this->body->setMode(BodyMode::DYNAMIC);
    this->body->setPosition({this->getX(), this->getY()});

    this->attribute = std::make_unique<SimpleAttribute>();
    this->attribute->setMoveSpeed(90.0f);
    this->attribute->setJumpSpeed(105.0f);
  }

  void bind(InputController &inputController);

  void update(float dt) override;
  void lastUpdate(float dt);

  void draw(Paint &paint) override;

  Direction getDirection() const;
  void setDirection(Direction direction);

  PlayerController *getController() const;

  Vec2 getCenter() const;

  Vec2 getFoot() const;
};
