#include "game/map/surface.h"

namespace celeste::game {

SurfaceType surfaceFromTile(char tile) {
  switch (tile) {
  case '1':
    return SurfaceType::Dirt;
  case '3':
    return SurfaceType::Snow;
  default:
    return SurfaceType::None;
  }
}

} // namespace celeste::game
