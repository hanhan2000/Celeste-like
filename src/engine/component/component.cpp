#include "component.h"

void Container::addComponent(Component *component) {
  component->parent = this;
  this->components.push_back(component);
}

void Container::draw(Canvas2D &canvas) {
  canvas.push(this->x, this->y);

  for (auto &component : this->components)
    component->draw(canvas);

  canvas.pop();
}
