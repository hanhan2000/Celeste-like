#include "component.h"

void TextureComponent::draw(Renderer *renderer) const {
  if (this->texture == nullptr)
    return;

  renderer->drawSprite(*this->texture, this->x, this->y);
}
