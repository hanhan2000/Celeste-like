#include "tileset.h"

TileSet::TileSet(Texture *texture, int tileWidth, int tileHeight)
    : texture(texture), tileWidth(tileWidth), tileHeight(tileHeight) {
  if (this->texture == nullptr || tileWidth <= 0 || tileHeight <= 0)
    return;

  this->col = this->texture->getWidth() / tileWidth;
  this->row = this->texture->getHeight() / tileHeight;
}

TileUV TileSet::getUV(int col, int row) {
  if (!this->isValid())
    return {};

  const float textureWidth = static_cast<float>(this->texture->getWidth());
  const float textureHeight = static_cast<float>(this->texture->getHeight());

  TileUV uv;
  uv.u0 = static_cast<float>(col) * this->tileWidth / textureWidth;
  uv.v0 = static_cast<float>(row) * this->tileHeight / textureHeight;
  uv.u1 = static_cast<float>(col + 1) * this->tileWidth / textureWidth;
  uv.v1 = static_cast<float>(row + 1) * this->tileHeight / textureHeight;

  return uv;
}
