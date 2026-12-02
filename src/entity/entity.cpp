#include "entity.h"

EntityAnimationManager::EntityAnimationManager(Animation idle, Animation run,
                                               Animation jump,
                                               Animation falling) {
  this->animations.insert({EntityState::IDLE, idle});
  this->animations.insert({EntityState::RUN, run});
  this->animations.insert({EntityState::JUMP, jump});
  this->animations.insert({EntityState::FALLING, falling});
}

void EntityAnimationManager::play(EntityState state) {
  // 切换 EntityState
  if (this->currentState != state) {
    this->animations.at(this->currentState).clear();
    this->currentState = state;
  }

  this->animations.at(state).play();
}
