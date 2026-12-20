#pragma once

namespace celeste::game {

enum class SurfaceType {
  None,
  Dirt,
  Snow,
};

SurfaceType surfaceFromTile(char tile);

} // namespace celeste::game
