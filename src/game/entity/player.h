#pragma once

#include "engine/animation/animation_machine.h"
#include "engine/asset/asset.h"
#include "engine/asset/texture.h"
#include "engine/entity/entity.h"
#include "engine/entity/state.h"
#include "engine/physics/vec.h"
#include "engine/render/paint.h"

#include <memory>
#include <random>
#include <string>

class InputController;
class ParticleManager;
class ParticleTypes;

class PlayerHair {
private:
  static constexpr int NODE_COUNT = 4;

  Texture *hairTexture = nullptr;
  Texture *bangsTexture = nullptr;

  Vec2 nodes[NODE_COUNT];
  Vec2 previousNode[NODE_COUNT];
  Vec2 displayNodes[NODE_COUNT];

  bool facingRight = false;
  bool initialized = false;

public:
  explicit PlayerHair(AssetManager &assetManager);

  void update(float dt, const Vec2 &head, bool facingRight);

  void present(float alpha, const Vec2 &head, bool facingRight);

  void draw(Paint &paint, int depth) const;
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

class PlayerInput {
private:
  bool left = false;
  bool right = false;
  bool up = false;
  bool jump = false;
  bool jumpPressed = false;

public:
  bool getLeft() const { return this->left; }
  void setLeft(bool value) { this->left = value; }

  bool getRight() const { return this->right; }
  void setRight(bool value) { this->right = value; }

  bool getUp() const { return this->up; }
  void setUp(bool value) { this->up = value; }

  bool getJump() const { return this->jump; }
  void setJump(bool value) { this->jump = value; }

  void setJumpPressed(bool value) { this->jumpPressed = value; }

  bool consumeJumpPressed() {
    if (!this->jumpPressed)
      return false;

    this->jumpPressed = false;
    return true;
  }
};

class Player : public PhysicsEntity2D {
private:
  AssetManager &assetManager;

  ParticleManager &particles;
  const ParticleTypes &particleTypes;

  Direction direction = Direction::NONE;

  PlayerInput input;

  EntityStateMachine<Player> stateMachine;

  AnimationStateMachine animator;

  std::unique_ptr<PlayerHair> hair;

  Vec2 renderPosition;

  std::mt19937 random{0};

public:
  ~Player() override {}

  Player(AssetManager &assetManager, ParticleManager &particles,
         const ParticleTypes &particleTypes);

  void bind(InputController &inputController);

  void update(float dt) override;
  void lastUpdate(float dt);

  void present(float alpha);

  void draw(Paint &paint) override;

  void setAnimationBool(const std::string &name, bool value);
  void setAnimationFloat(const std::string &name, float value);
  void setAnimationTrigger(const std::string &name);

  Direction getDirection() const;
  void setDirection(Direction direction);

  PlayerInput &getInput();

  Vec2 getCenter() const;

  Vec2 getFoot() const;

  Vec2 getRenderFoot() const;
};
