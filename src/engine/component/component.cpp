#include "component.h"

void Container::addComponent(Component *component) {
  component->parent = this;
  this->components.push_back(component);
}

void Container::draw(Paint &paint) {
  paint.push(this->x, this->y);

  for (auto &component : this->components)
    component->draw(paint);

  paint.pop();
}
