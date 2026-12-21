#include "game/asset/texture_atlas.h"

#include <algorithm>
#include <utility>

namespace celeste::game {

using namespace celeste::asset;
using namespace celeste::render;

std::string TextureAtlas::normalize(std::string_view name) {
  std::string result(name);
  std::replace(result.begin(), result.end(), '\\', '/');

  if (result.ends_with(".png"))
    result.resize(result.size() - 4);

  return result;
}

bool TextureAtlas::create(
    std::shared_ptr<Texture> texture,
    std::unordered_map<std::string, Subtexture> frames) {
  if (texture == nullptr || frames.empty())
    return false;

  this->texture = std::move(texture);
  this->frames = std::move(frames);
  return true;
}

const Subtexture *TextureAtlas::get(std::string_view name) const {
  const std::string key = TextureAtlas::normalize(name);
  const auto it = this->frames.find(key);

  if (it == this->frames.end())
    return nullptr;

  return &it->second;
}

} // namespace celeste::game
