#pragma once

#include "asset/animation.h"
#include "component/texture_component.h"
#include "render/paint.h"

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
    auto it = this->animations.find(this->currentState);

    if (it == this->animations.end())
      return nullptr;

    return it->second.getCurrentFrame();
  }
};

// 不出意外，此类未来将重构
class Entity : public TextureComponent {
protected:
  EntityAnimationManager *animationManager;

  EntityState state = EntityState::IDLE;

public:
  Entity(int width, int height) : TextureComponent(width, height, nullptr) {}

  EntityState getState() { return this->state; }

  void setState(EntityState state) { this->state = state; }

  void draw(Paint &paint) override;
};
