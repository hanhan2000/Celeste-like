#pragma once

enum class SurfaceType {
  None,
  Dirt,
  Snow,
};

SurfaceType surfaceFromTile(char tile);
