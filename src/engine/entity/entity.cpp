#include "entity.h"

EntityAnimationManager::EntityAnimationManager() {
  this->animations.insert({EntityState::RUN, {}});
  this->animations.insert({EntityState::JUMP, {}});
  this->animations.insert({EntityState::IDLE, {}});
  this->animations.insert({EntityState::SNAKE, {}});
  this->animations.insert({EntityState::FALLING, {}});
}

void EntityAnimationManager::setAnimation(EntityState state,
                                          Animation animation) {
  this->animations.insert_or_assign(state, animation);
}

void EntityAnimationManager::play(EntityState state) {
  // 切换 EntityState
  if (this->currentState != state) {
    this->animations.at(this->currentState).clear();
    this->currentState = state;
  }

  this->animations.at(state).play();
}

void Entity2D::draw(Paint &paint) {
  this->animationManager->play(this->state);

  paint.draw(this->animationManager->getCurrentFrame()->getTexture()->getId(),
             0, 0, 50, 50);
}
