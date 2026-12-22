#pragma once

#include "engine/animation/animation_machine.h"
#include "engine/entity/physics_entity.h"
#include "engine/entity/state.h"
#include "engine/math/vec.h"
#include "engine/physics/character2d.h"
#include "engine/render/canvas2d.h"
#include "engine/render/color.h"
#include "engine/render/texture.h"
#include "engine/script/task.h"
#include "game/entity/collectible/strawberry_trail.h"
#include "game/entity/player_attribute.h"
#include "game/entity/player_snapshot.h"
#include "game/render/lighting/light_source.h"

#include <memory>
#include <string>

namespace celeste::asset {
class AssetScope;
}

namespace celeste::input {
class InputContext;
}

namespace celeste::physics {
class PhysicsWorld2D;
}

namespace celeste::game {

class PlayerFrame;

class PlayerHair {
public:
  static constexpr render::Color NORMAL_COLOR =
      render::Color::fromHex(0xAC3232);
  static constexpr render::Color USED_COLOR = render::Color::fromHex(0x44B7FF);

private:
  static constexpr int NODE_COUNT = PlayerSnapshot::HAIR_NODE_COUNT;

  static constexpr render::Color TWO_DASH_COLOR =
      render::Color::fromHex(0xFF6DEF);
  static constexpr render::Color FLASH_COLOR{1.0f, 1.0f, 1.0f, 1.0f};

  static constexpr float FLASH_TIME = .05f;

  render::Texture *hairTexture = nullptr;
  render::Texture *bangsTexture = nullptr;

  math::Vec2 nodes[NODE_COUNT];
  math::Vec2 previousNode[NODE_COUNT];
  math::Vec2 displayNodes[NODE_COUNT];

  bool facingRight = false;
  bool initialized = false;

  render::Color color = PlayerHair::NORMAL_COLOR;

  int lastDashes = 0;
  float flashTimer = 0.0f;
  bool colorInitialized = false;

public:
  explicit PlayerHair(asset::AssetScope &assets);

  void update(float dt, const math::Vec2 &head, bool facingRight);

  void reset();

  void updateColor(float dt, int dashes, int maxDashes);

  void present(float alpha, const math::Vec2 &head, bool facingRight);

  void capture(PlayerSnapshot &snapshot) const;

  void draw(render::Canvas2D &canvas, int depth, float horizontalScale) const;
};

class PlayerFlash {
private:
  static constexpr float INTERVAL = .05f;
  static constexpr render::Color TIRED_COLOR{1.0f, 0.0f, 0.0f, 1.0f};

  float timer = 0.0f;
  bool visible = false;

public:
  void update(float dt);

  render::Color getColor(bool tired) const;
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
  bool down = false;
  bool grab = false;
  bool jump = false;
  bool jumpPressed = false;
  bool dashPressed = false;

public:
  bool getLeft() const { return this->left; }
  void setLeft(bool value) { this->left = value; }

  bool getRight() const { return this->right; }
  void setRight(bool value) { this->right = value; }

  bool getUp() const { return this->up; }
  void setUp(bool value) { this->up = value; }

  bool getDown() const { return this->down; }
  void setDown(bool value) { this->down = value; }

  bool getGrab() const { return this->grab; }
  void setGrab(bool value) { this->grab = value; }

  bool getJump() const { return this->jump; }
  void setJump(bool value) { this->jump = value; }

  void setJumpPressed(bool value) { this->jumpPressed = value; }

  bool consumeJumpPressed() {
    if (!this->jumpPressed)
      return false;

    this->jumpPressed = false;
    return true;
  }

  void setDashPressed(bool value) { this->dashPressed = value; }

  bool consumeDashPressed() {
    if (!this->dashPressed)
      return false;

    this->dashPressed = false;
    return true;
  }
};

class Player : public entity::PhysicsEntity2D, public LightEmitter {
private:
  static constexpr float BODY_WIDTH = 8.0f;
  static constexpr float BODY_HEIGHT = 11.0f;
  static constexpr float DUCK_BODY_HEIGHT = 6.0f;
  static constexpr float UNDUCK_CHECK_INSET = .01f;
  static constexpr float SCALE_RECOVERY = 1.75f;
  static constexpr float CLIMB_BOUNDS_CHECK_DIST = 2.0f;
  static constexpr float MAX_LIFT_BOOST_X = 250.0f;
  static constexpr float MAX_LIFT_BOOST_Y = 130.0f;

  physics::PhysicsWorld2D *physics = nullptr;

  physics::CharacterController2D controller;

  PlayerAttribute playerAttribute;

  Direction direction = Direction::NONE;

  PlayerInput input;

  entity::EntityStateMachine<Player> stateMachine;

  animation::AnimationStateMachine animator;

  const PlayerFrame *previousFrame = nullptr;

  bool wallSlideLoopActive = false;

  std::unique_ptr<PlayerHair> hair;
  render::Subtexture goldenBerryFrame;

  PlayerFlash flash;

  LightSource light;

  math::Vec2 renderPosition;

  math::Vec2 scale{1.0f, 1.0f};

  math::Vec2 levelBoundsMin;
  math::Vec2 levelBoundsMax;
  bool hasLevelBounds = false;

  bool fastJump = false;
  bool onGround = false;
  bool dead = false;
  bool frozen = false;

  math::Vec2 cameraAnchor;
  math::Vec2 cameraAnchorLerp;
  bool cameraAnchorIgnoreX = false;
  bool cameraAnchorIgnoreY = false;

  bool carryingGoldenBerry = false;

  StrawberryTrail strawberryTrail;

  float jumpGraceTimer = 0.0f;
  float jumpBufferTimer = 0.0f;
  float varJumpTimer = 0.0f;
  float varJumpSpeed = 0.0f;
  bool autoJump = false;

  int dashes = 0;
  float dashCooldownTimer = 0.0f;
  float dashRefillCooldownTimer = 0.0f;
  float dashBufferTimer = 0.0f;

  float wallSlideTimer = 0.0f;
  int wallSlideDir = 0; // -1 左墙，0 未扒墙，1 右墙

  float stamina = 0.0f;
  bool climbing = false;
  bool ducking = false;
  int climbMove = 0; // -1 向上，0 静止，1 向下
  int climbHopDir = 0;
  int forceMoveDir = 0;
  float forceMoveTimer = 0.0f;

  void updateTimers(float dt);

  void updateScale(float dt);

  void updateAnimationParameters();

  void updateFrameSounds(const PlayerFrame &frame);

  void updateWallSlideSound();

  bool isBlockedAtOffset(const math::Vec2 &offset) const;

  // 被移动实体挤压且推不动时由物理系统回调；当前直接死亡
  bool onPushBlocked(const math::Vec2 &displacement,
                     const physics::Body2D &pusher);

public:
  ~Player() override {}

  Player();

  PlayerAttribute &getAttribute();
  const PlayerAttribute &getAttribute() const;

  void onAttach() override;

  void bind(input::InputContext &inputContext);

  bool isDead() const { return this->dead; }
  bool isFrozen() const { return this->frozen; }
  bool isOnGround() const { return this->onGround; }
  bool isOnSafeGround() const {
    return !this->dead && !this->frozen && this->onGround;
  }

  StrawberryTrail &getStrawberryTrail() { return this->strawberryTrail; }

  bool getLight(LightSource &light) const override;

  void setFrozen(bool value);

  void die();
  void respawn(const math::Vec2 &foot);

  void update(float dt) override;
  void lastUpdate(float dt);

  void present(float alpha);

  PlayerSnapshot captureSnapshot() const;

  void draw(render::Canvas2D &canvas) override;

  void setAnimationBool(const std::string &name, bool value);
  void setAnimationFloat(const std::string &name, float value);
  void setAnimationTrigger(const std::string &name);
  void playAnimation(const std::string &name);

  bool isBlocked(const math::Vec2 &direction) const;
  bool isBlocked(const math::Vec2 &direction, float distance) const;
  bool isSolidAt(const math::Vec2 &point) const;

  void setLevelBounds(const math::Vec2 &min, const math::Vec2 &max);

  bool isWithinClimbBounds(int direction) const;

  bool isDucking() const { return this->ducking; }
  void setDucking(bool value);
  bool canUnduck() const;
  void setScale(const math::Vec2 &value) { this->scale = value; }

  physics::CharacterController2D &getController() { return this->controller; }
  const physics::CharacterController2D &getController() const {
    return this->controller;
  }

  bool canUseDash() const;
  bool isDashing() const;
  bool hasDashBuffered() const;
  void consumeDashBuffer();
  bool useRefill(bool twoDashes);
  void superBounce(float fromY);

  int getDashes() const { return this->dashes; }

  void consumeDash();
  void setDashCooldownTimer(float value);
  void setDashRefillCooldownTimer(float value);
  void refillDash();

  math::Vec2 getCameraFocus() const;
  void setCameraAnchor(const math::Vec2 &anchor, const math::Vec2 &lerp,
                       bool ignoreX, bool ignoreY);
  void clearCameraAnchor();

  bool hasGoldenBerry() const { return this->carryingGoldenBerry; }
  void setGoldenBerry(bool value) { this->carryingGoldenBerry = value; }

  void onTransition();
  void beforeUpTransition();

  bool hasJumpBuffered() const;
  void consumeJumpBuffer();

  float getJumpGraceTimer() const { return this->jumpGraceTimer; }
  void setJumpGraceTimer(float value) { this->jumpGraceTimer = value; }

  float getVarJumpTimer() const { return this->varJumpTimer; }
  void setVarJumpTimer(float value) { this->varJumpTimer = value; }

  bool isJumpHeld() const {
    return this->input.getJump() || this->autoJump;
  }
  void setAutoJump(bool value) { this->autoJump = value; }

  float getVarJumpSpeed() const { return this->varJumpSpeed; }
  void setVarJumpSpeed(float value) { this->varJumpSpeed = value; }

  math::Vec2 getLiftBoost() const;

  float getWallSlideTimer() const { return this->wallSlideTimer; }
  void resetWallSlideTimer();

  int getWallSlideDir() const { return this->wallSlideDir; }
  void setWallSlideDir(int direction) { this->wallSlideDir = direction; }

  float getStamina() const { return this->stamina; }
  void consumeStamina(float amount);
  void refillStamina();
  bool isTired() const;

  void setClimbing(bool value) { this->climbing = value; }
  bool isClimbing() const { return this->climbing; }
  void setClimbMove(int value) { this->climbMove = value; }

  void forceMove(int direction, float time) {
    this->forceMoveDir = direction;
    this->forceMoveTimer = time;
  }

  int getForceMoveDir() const { return this->forceMoveDir; }
  bool isForcingMove() const { return this->forceMoveTimer > 0.0f; }

  void setClimbHopDir(int direction) { this->climbHopDir = direction; }
  int getClimbHopDir() const { return this->climbHopDir; }
  void clearClimbHopDir() { this->climbHopDir = 0; }

  Direction getDirection() const;
  void setDirection(Direction direction);

  // 当前生效的水平输入：forceMove 优先于真实按键
  int getMoveX() const;

  PlayerInput &getInput();

  math::Vec2 getCenter() const;

  // 玩家朝向一侧的墙面采样点，用于解析抓墙、爬墙音效的地表
  math::Vec2 getWallPoint() const;

  math::Vec2 getFoot() const;

  math::Vec2 getRenderFoot() const;

  // 过场脚本用的自动行走（类似 Celeste 的 DummyWalkTo）
  script::Task walkTo(float targetX, bool exact = false);

  void setFootX(float x);
};

} // namespace celeste::game
