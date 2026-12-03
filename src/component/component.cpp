#include "component.h"

void Container::addComponent(Component *component) {
  component->parent = this;
  this->components.push_back(component);
}
