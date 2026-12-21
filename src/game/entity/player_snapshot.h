#pragma once

#include "engine/math/vec.h"
#include "engine/render/texture.h"

#include <array>

namespace celeste::game {

struct PlayerSnapshot {
  static constexpr int HAIR_NODE_COUNT = 4;

  math::Vec2 position;
  math::Vec2 bodySize;
  render::Subtexture frame;
  math::Vec2 scale{1.0f, 1.0f};
  int facing = 1;

  std::array<math::Vec2, HAIR_NODE_COUNT> hairNodes;
  bool hairFacingRight = true;
  render::Texture *hairTexture = nullptr;
  render::Texture *bangsTexture = nullptr;
};

} // namespace celeste::game
