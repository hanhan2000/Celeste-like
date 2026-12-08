#include "texture_component.h"

void TextureComponent::draw(Paint &paint) {
  paint.draw(this->texture->getId(), this->x, this->y, this->width,
             this->height);
}
