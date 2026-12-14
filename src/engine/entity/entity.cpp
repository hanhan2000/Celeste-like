#include "entity.h"
#include "engine/asset/animation.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"

EntityAnimationManager::EntityAnimationManager() {
  this->animations.insert({EntityState::RUN, {}});
  this->animations.insert({EntityState::JUMP, {}});
  this->animations.insert({EntityState::IDLE, {}});
  this->animations.insert({EntityState::SNAKE, {}});
  this->animations.insert({EntityState::FALLING, {}});
}

void EntityAnimationManager::setAnimation(EntityState state,
                                          Animation *animation) {
  this->animations.insert_or_assign(state, animation);
}

void EntityAnimationManager::play(EntityState state) {
  Animation *nextAnim = this->animations.at(state);

  if (nextAnim == nullptr)
    return;

  // 切换 EntityState
  if (this->currentState != state) {
    Animation *currentAnim = this->animations.at(this->currentState);

    if (currentAnim != nullptr)
      currentAnim->clear();

    this->currentState = state;
  }

  this->animations.at(state)->play();
}

float SimpleEntity2D::getX() const { return this->body->getPosition().getX(); }

void SimpleEntity2D::setX(float x) {
  this->body->setPosition({x, this->getY()});
}

float SimpleEntity2D::getY() const { return this->body->getPosition().getY(); }

void SimpleEntity2D::setY(float y) {
  this->body->setPosition({this->getX(), y});
}

EntityState SimpleEntity2D::getState() const { return this->state; }

void SimpleEntity2D::setState(EntityState state) { this->state = state; }

Body2D *SimpleEntity2D::getBody() { return this->body; }

void SimpleEntity2D::draw(Paint &paint) {
  this->animationManager->play(this->state);

  paint.draw(this->animationManager->getCurrentFrame()
                 ->getSubtexture()
                 .getTexture()
                 ->getId(),
             this->getX(), this->getY(), 50, 50);
}
