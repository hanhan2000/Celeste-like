#pragma once

#include "../asset/animation.h"

#include <unordered_map>

enum EntityState {
  IDLE,
  RUN,
  JUMP,
  FALLING,
};

class EntityAnimationManager {
private:
  /** 当前 EntityState，用于动画切换 */
  EntityState currentState = EntityState::IDLE;

  std::unordered_map<EntityState, Animation> animations;

public:
  EntityAnimationManager(Animation idle, Animation run, Animation jump,
                         Animation falling);

  void play(EntityState state);

  Frame *getCurrentFrame() {
    auto it = this->animations.find(this->currentState);

    if (it == this->animations.end())
      return nullptr;

    return it->second.getCurrentFrame();
  }
};
// class Entity : public TextureComponent {
// private:
//   /** 角色状态 */
//   EntityState state = EntityState::IDLE;
//
// protected:
//   /** 实体动画 */
//   EntityAnimationManager animationManager;
//
// public:
//   Entity(EntityAnimationManager manager)
//       : TextureComponent(50, 50, nullptr), animationManager(manager) {}
//
//   EntityState getState() { return this->state; }
//
//   void setState(EntityState state) { this->state = state; }
// };
