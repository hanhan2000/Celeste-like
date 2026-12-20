#include "game/asset/player_animation.h"

#include <utility>

namespace celeste::game {

bool PlayerAnimation::create(
  std::shared_ptr<asset::Texture> texture, bool loop,
  std::vector<std::unique_ptr<animation::Frame>> frames) {
  if (texture == nullptr)
    return false;

  this->texture = std::move(texture);
  this->loop = loop;
  this->frames = std::move(frames);
  return true;
}

} // namespace celeste::game
