#include "component.h"

void Container::addComponent(Component *component) {
  component->parent = this;
  this->components.push_back(component);
}

void TextureComponent::draw(Renderer *renderer) {
  if (this->texture == nullptr)
    return;

  renderer->drawSprite(*this->texture, this->x, this->y);
}
