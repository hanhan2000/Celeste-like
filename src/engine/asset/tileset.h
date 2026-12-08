#pragma once

#include "texture.h"

struct TileUV {
  float u0 = 0.0f;
  float v0 = 0.0f;
  float u1 = 0.0f;
  float v1 = 0.0f;
};

class TileSet {
private:
  Texture *texture;

  int tileWidth = 0;
  int tileHeight = 0;

  int row = 0;
  int col = 0;

public:
  TileSet() = default;
  TileSet(Texture *texture, int tileWidth, int tileHeight);

  int getCols() const { return this->col; }

  int getRows() const { return this->row; }

  bool isValid() const { return this->texture != nullptr; }

  TileUV getUV(int col, int row);
};
