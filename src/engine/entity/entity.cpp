#include "entity.h"
#include "engine/asset/animation.h"
#include "engine/entity/attribute.h"
#include "engine/physics/body.h"
#include "engine/physics/vec.h"
#include <string>

EntityAnimationManager::EntityAnimationManager() {}

void EntityAnimationManager::setAnimation(std::string state,
                                          Animation *animation) {
  this->animations.insert_or_assign(state, animation);
}

void EntityAnimationManager::play(const std::string &state, float dt) {
  const auto it = this->animations.find(state);

  if (it == this->animations.end() || it->second == nullptr)
    return;

  // 切换 EntityState
  if (this->currentState != state) {
    const auto current = this->animations.find(this->currentState);

    if (current != this->animations.end() && current->second != nullptr)
      current->second->clear();

    this->currentState = state;
  }

  it->second->play(dt);
}

Attribute &SimpleEntity2D::getAttribute() { return *this->attribute.get(); }

const Attribute &SimpleEntity2D::getAttribute() const {
  return *this->attribute.get();
}

float SimpleEntity2D::getX() const { return this->body->getPosition().getX(); }

void SimpleEntity2D::setX(float x) {
  this->body->setPosition({x, this->getY()});
}

float SimpleEntity2D::getY() const { return this->body->getPosition().getY(); }

void SimpleEntity2D::setY(float y) {
  this->body->setPosition({this->getX(), y});
}

std::string SimpleEntity2D::getState() const { return this->state; }

void SimpleEntity2D::setState(std::string state) { this->state = state; }

Body2D *SimpleEntity2D::getBody() { return this->body; }

void SimpleEntity2D::draw(Paint &paint) {
  const Frame *frame = this->animationManager == nullptr
                           ? nullptr
                           : this->animationManager->getCurrentFrame();

  paint.draw(frame->getSubtexture().getTexture()->getId(), this->getX(),
             this->getY(), 50, 50);
}
