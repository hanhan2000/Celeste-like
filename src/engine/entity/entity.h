#pragma once

#include "engine/asset/animation.h"
#include "engine/core/transform.h"
#include "engine/physics/body.h"
#include "engine/render/paint.h"

#include <glad/gl.h>
#include <unordered_map>

enum EntityState {
  IDLE,
  RUN,
  JUMP,
  FALLING,
  SNAKE,
};

class EntityAnimationManager {
private:
  /** 当前 EntityState，用于动画切换 */
  EntityState currentState = EntityState::IDLE;

  std::unordered_map<EntityState, Animation *> animations;

public:
  EntityAnimationManager();
  ~EntityAnimationManager();

  void setAnimation(EntityState state, Animation *animation);

  void play(EntityState state);

  const Frame *getCurrentFrame() const {
    Animation *animation = this->animations.at(this->currentState);

    if (animation == nullptr)
      return nullptr;

    return this->animations.at(this->currentState)->getCurrentFrame();
  }
};

// 不出意外，此类未来将重构
class Entity2D {
protected:
  Transform2D transform;

public:
  virtual ~Entity2D() = default;

  virtual float getX() const = 0;
  virtual void setX(float x) = 0;

  virtual float getY() const = 0;
  virtual void setY(float y) = 0;

  virtual EntityState getState() const = 0;
  virtual void setState(EntityState state) = 0;

  virtual Body2D *getBody() = 0;

  virtual void update(float dt) = 0;

  virtual void draw(Paint &paint) = 0;

  Transform2D &getTransform() { return this->transform; }

  const Transform2D &getTransform() const { return this->transform; }
};

class SimpleEntity2D : public Entity2D {
protected:
  Body2D *body = new Body2D();

  EntityAnimationManager *animationManager = nullptr;

  EntityState state = EntityState::IDLE;

public:
  SimpleEntity2D() { this->body->attachTransform(&this->transform); }

  float getX() const override;
  void setX(float x) override;

  float getY() const override;
  void setY(float y) override;

  EntityState getState() const override;
  void setState(EntityState state) override;

  Body2D *getBody() override;

  void draw(Paint &paint) override;
};
