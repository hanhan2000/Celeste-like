#pragma once

#include "engine/asset/animation.h"
#include "engine/component/texture_component.h"
#include "engine/physics/body.h"
#include "engine/physics/physics.h"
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

  std::unordered_map<EntityState, Animation> animations;

public:
  EntityAnimationManager();
  ~EntityAnimationManager();

  void setAnimation(EntityState state, Animation animation);

  void play(EntityState state);

  Frame *getCurrentFrame() {
    return this->animations.at(this->currentState).getCurrentFrame();
  }
};

// 不出意外，此类未来将重构
class Entity2D : public TextureComponent {
protected:
  EntityAnimationManager *animationManager;

  EntityState state = EntityState::IDLE;

  Body2D *body = nullptr;

public:
  Entity2D(int width, int height) : TextureComponent(width, height, nullptr) {}

  EntityState getState() { return this->state; }

  void setState(EntityState state) { this->state = state; }

  void draw(Paint &paint) override;
};
