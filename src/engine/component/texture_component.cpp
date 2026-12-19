#include "texture_component.h"

void TextureComponent::draw(Canvas2D &canvas) {
  canvas.draw(this->texture->getId(), this->x, this->y, this->width,
              this->height);
}
