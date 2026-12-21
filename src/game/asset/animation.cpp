#include "game/asset/animation.h"

#include <utility>

namespace celeste::game {

bool Animation::create(
    std::shared_ptr<render::Texture> texture, bool loop,
    std::vector<std::unique_ptr<animation::Frame>> frames) {
  if (texture == nullptr)
    return false;

  this->texture = std::move(texture);
  this->loop = loop;
  this->frames = std::move(frames);
  return true;
}

} // namespace celeste::game
